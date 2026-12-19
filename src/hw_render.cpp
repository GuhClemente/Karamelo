#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <gl/GL.h>
#pragma comment(lib, "opengl32.lib")
#elif defined(__APPLE__)
#include "compat_win32.h"
#include <OpenGL/gl.h>
#ifndef APIENTRY
#define APIENTRY
#endif
#else
#include "compat_win32.h"
#include <GL/gl.h>
#ifndef APIENTRY
#define APIENTRY
#endif
#endif
#include <algorithm>
#include <stdio.h>
#include <string.h>

#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>

#include "libretro.h"
#include "hw_render.h"

// ---------------------------------------------------------------------------
// Framebuffer-object entry points.
//
// opengl32.lib on Windows only exports GL 1.1, so everything FBO-related has to
// come through SDL_GL_GetProcAddress at runtime.
// ---------------------------------------------------------------------------
#define GL_FRAMEBUFFER            0x8D40
#define GL_RENDERBUFFER           0x8D41
#define GL_COLOR_ATTACHMENT0      0x8CE0
#define GL_DEPTH_ATTACHMENT       0x8D00
#define GL_DEPTH_STENCIL_ATTACHMENT 0x821A
#define GL_DEPTH24_STENCIL8       0x88F0
#define GL_DEPTH_COMPONENT24      0x81A6
#define GL_FRAMEBUFFER_COMPLETE   0x8CD5
#define GL_BGRA_EXT               0x80E1
#define GL_CLAMP_TO_EDGE          0x812F

typedef void (APIENTRY *PFN_glGenFramebuffers)(GLsizei, GLuint*);
typedef void (APIENTRY *PFN_glBindFramebuffer)(GLenum, GLuint);
typedef void (APIENTRY *PFN_glDeleteFramebuffers)(GLsizei, const GLuint*);
typedef void (APIENTRY *PFN_glFramebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint);
typedef void (APIENTRY *PFN_glGenRenderbuffers)(GLsizei, GLuint*);
typedef void (APIENTRY *PFN_glBindRenderbuffer)(GLenum, GLuint);
typedef void (APIENTRY *PFN_glDeleteRenderbuffers)(GLsizei, const GLuint*);
typedef void (APIENTRY *PFN_glRenderbufferStorage)(GLenum, GLenum, GLsizei, GLsizei);
typedef void (APIENTRY *PFN_glFramebufferRenderbuffer)(GLenum, GLenum, GLenum, GLuint);
typedef GLenum (APIENTRY *PFN_glCheckFramebufferStatus)(GLenum);

static PFN_glGenFramebuffers         p_glGenFramebuffers = NULL;
static PFN_glBindFramebuffer         p_glBindFramebuffer = NULL;
static PFN_glDeleteFramebuffers      p_glDeleteFramebuffers = NULL;
static PFN_glFramebufferTexture2D    p_glFramebufferTexture2D = NULL;
static PFN_glGenRenderbuffers        p_glGenRenderbuffers = NULL;
static PFN_glBindRenderbuffer        p_glBindRenderbuffer = NULL;
static PFN_glDeleteRenderbuffers     p_glDeleteRenderbuffers = NULL;
static PFN_glRenderbufferStorage     p_glRenderbufferStorage = NULL;
static PFN_glFramebufferRenderbuffer p_glFramebufferRenderbuffer = NULL;
static PFN_glCheckFramebufferStatus  p_glCheckFramebufferStatus = NULL;

static SDL_Window*  g_gl_window = NULL;
static SDL_GLContext g_gl_ctx = NULL;
static bool  g_gl_ready = false;
static bool  g_gl_is_core_profile = false;
static int   g_gl_ver_major = 0;
static int   g_gl_ver_minor = 0;

static GLuint g_fbo = 0;
static GLuint g_color_tex = 0;
static GLuint g_depth_rb = 0;
static unsigned g_surface_w = 0;
static unsigned g_surface_h = 0;

static struct retro_hw_render_callback g_hw_cb;
static bool g_hw_active = false;
static bool g_context_live = false;
static bool g_reset_redeliver = false;   // see HwSetRenderCallback
// Scaled read-back target (HwReadPixelsScaled).
static GLuint g_down_fbo = 0, g_down_tex = 0;
static unsigned g_down_w = 0, g_down_h = 0;

static void HwLog(const char* fmt, ...)
{
	char buf[512];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);

	FILE* f = fopen("karamelo.log", "a");
	if (f) { fprintf(f, "[INFO] [HW] %s\n", buf); fclose(f); }
}

static void* GlProc(const char* name)
{
	// SDL_GL_GetProcAddress already handles the "core GL 1.1 entry points
	// live in opengl32.dll, not the ICD" fallback internally - the manual
	// wglGetProcAddress + GetProcAddress(opengl32.dll) dance this used to
	// need is exactly what SDL does for us here.
	return (void*)SDL_GL_GetProcAddress(name);
}

// HwShutdown() is the public, tear-down-everything version. The window is
// kept when destroy_window is false: see the comment in HwInit below.
static void HwShutdownInternal(bool destroy_window);

static bool HwInitWithProfile(bool want_core_profile, unsigned min_major, unsigned min_minor)
{
	if (g_gl_ready)
	{
		const bool ver_ok = !want_core_profile || (min_major == 0) ||
			(g_gl_ver_major * 10 + g_gl_ver_minor >= (int)min_major * 10 + (int)min_minor);
		if (g_gl_is_core_profile == want_core_profile && ver_ok)
			return true;

		// Startup probe (or a prior core) built a different GL profile (e.g.
		// Compatibility / macOS 2.1 fallback vs Core Profile 3.2+ needed by
		// PCSX2 / Play! / Dolphin / Citra). Rebuild only the context while
		// keeping the hidden window on its owning thread.
		HwLog("trocando perfil OpenGL (%s %d.%d -> %s %u.%u)",
			g_gl_is_core_profile ? "core" : "compat", g_gl_ver_major, g_gl_ver_minor,
			want_core_profile ? "core" : "compat", min_major, min_minor);
		HwShutdownInternal(false);
	}

	// Enable GPU driver threaded optimizations and persistent shader disk cache
#ifdef _WIN32
	_putenv("__GL_THREADED_OPTIMIZATIONS=1");
	_putenv("__GL_SHADER_DISK_CACHE=1");
#else
	setenv("__GL_THREADED_OPTIMIZATIONS", "1", 1);
	setenv("__GL_SHADER_DISK_CACHE", "1", 1);
#endif

	const bool created_window_here = (g_gl_window == NULL);
	if (created_window_here)
	{
		// A hidden 1x1 window is enough: we never present through GL, we read
		// the FBO back and let the existing GDI/SDL path put it on screen.
		SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
		SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

		g_gl_window = SDL_CreateWindow("KarameloGL", 1, 1, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
		if (!g_gl_window) { HwLog("SDL_CreateWindow falhou: %s", SDL_GetError()); return false; }
	}

	// Compatibility profile is the default for cores that mix shaders with
	// fixed-function calls (Flycast, Mupen64Plus). Cores that explicitly ask
	// for RETRO_HW_CONTEXT_OPENGL_CORE (PCSX2, Play!, Dolphin, Citra, Hikaru)
	// get Core Profile 3.2-4.6 so modern drivers (especially macOS / strict
	// Mesa) do not drop them down to OpenGL 2.1.
	static const int core_versions[][2]   = { {4,6},{4,5},{4,3},{4,1},{3,3},{3,2} };
	static const int compat_versions[][2] = { {4,6},{4,5},{4,3},{4,1},{3,3} };

	g_gl_ctx = NULL;
	bool got_core = false;
	if (want_core_profile)
	{
		SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
		SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
#ifdef __APPLE__
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#else
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
#endif
		for (int i = 0; i < 6 && !g_gl_ctx; i++)
		{
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, core_versions[i][0]);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, core_versions[i][1]);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
			g_gl_ctx = SDL_GL_CreateContext(g_gl_window);
		}
		if (g_gl_ctx) got_core = true;
	}

	if (!g_gl_ctx)
	{
		SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
		SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
		for (int i = 0; i < 5 && !g_gl_ctx; i++)
		{
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, compat_versions[i][0]);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, compat_versions[i][1]);
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
			g_gl_ctx = SDL_GL_CreateContext(g_gl_window);
		}
	}

	if (!g_gl_ctx)
	{
		HwLog("nenhuma versao 4.x/3.3 aceita - tentando contexto padrao do driver");
		SDL_GL_ResetAttributes();
		SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
		SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
		g_gl_ctx = SDL_GL_CreateContext(g_gl_window);
	}

	if (!g_gl_ctx)
	{
		HwLog("SDL_GL_CreateContext falhou: %s", SDL_GetError());
		HwShutdownInternal(created_window_here);
		return false;
	}

	if (!SDL_GL_MakeCurrent(g_gl_window, g_gl_ctx))
	{
		HwLog("SDL_GL_MakeCurrent falhou: %s", SDL_GetError());
		HwShutdownInternal(created_window_here);
		return false;
	}

	p_glGenFramebuffers         = (PFN_glGenFramebuffers)GlProc("glGenFramebuffers");
	p_glBindFramebuffer         = (PFN_glBindFramebuffer)GlProc("glBindFramebuffer");
	p_glDeleteFramebuffers      = (PFN_glDeleteFramebuffers)GlProc("glDeleteFramebuffers");
	p_glFramebufferTexture2D    = (PFN_glFramebufferTexture2D)GlProc("glFramebufferTexture2D");
	p_glGenRenderbuffers        = (PFN_glGenRenderbuffers)GlProc("glGenRenderbuffers");
	p_glBindRenderbuffer        = (PFN_glBindRenderbuffer)GlProc("glBindRenderbuffer");
	p_glDeleteRenderbuffers     = (PFN_glDeleteRenderbuffers)GlProc("glDeleteRenderbuffers");
	p_glRenderbufferStorage     = (PFN_glRenderbufferStorage)GlProc("glRenderbufferStorage");
	p_glFramebufferRenderbuffer = (PFN_glFramebufferRenderbuffer)GlProc("glFramebufferRenderbuffer");
	p_glCheckFramebufferStatus  = (PFN_glCheckFramebufferStatus)GlProc("glCheckFramebufferStatus");

	if (!p_glGenFramebuffers || !p_glBindFramebuffer || !p_glFramebufferTexture2D ||
		!p_glCheckFramebufferStatus)
	{
		HwLog("driver sem suporte a FBO");
		HwShutdownInternal(created_window_here);
		return false;
	}

	const char* ver = (const char*)glGetString(GL_VERSION);
	const char* ren = (const char*)glGetString(GL_RENDERER);
	g_gl_ver_major = 0;
	g_gl_ver_minor = 0;
	if (ver) sscanf(ver, "%d.%d", &g_gl_ver_major, &g_gl_ver_minor);
	g_gl_is_core_profile = got_core;
	HwLog("contexto OpenGL criado (%s): %s | %s",
		g_gl_is_core_profile ? "core" : "compat", ver ? ver : "?", ren ? ren : "?");

	g_gl_ready = true;
	return true;
}

bool HwInit()
{
	return HwInitWithProfile(false, 0, 0);
}

static void HwShutdownInternal(bool destroy_window)
{
	if (g_gl_ctx)
	{
		SDL_GL_MakeCurrent(g_gl_window, g_gl_ctx);

		if (g_fbo && p_glDeleteFramebuffers) p_glDeleteFramebuffers(1, &g_fbo);
		if (g_depth_rb && p_glDeleteRenderbuffers) p_glDeleteRenderbuffers(1, &g_depth_rb);
		if (g_color_tex) glDeleteTextures(1, &g_color_tex);
		if (g_down_fbo && p_glDeleteFramebuffers) p_glDeleteFramebuffers(1, &g_down_fbo);
		if (g_down_tex) glDeleteTextures(1, &g_down_tex);

		g_fbo = g_depth_rb = g_color_tex = 0;
		g_down_fbo = g_down_tex = 0;
		g_down_w = g_down_h = 0;

		SDL_GL_MakeCurrent(g_gl_window, NULL);
		SDL_GL_DestroyContext(g_gl_ctx);
		g_gl_ctx = NULL;
	}

	if (destroy_window && g_gl_window) { SDL_DestroyWindow(g_gl_window); g_gl_window = NULL; }

	g_gl_ready = false;
	g_gl_is_core_profile = false;
	g_gl_ver_major = 0;
	g_gl_ver_minor = 0;
	g_hw_active = false;
	g_context_live = false;
	memset(&g_hw_cb, 0, sizeof(g_hw_cb));
	g_surface_w = g_surface_h = 0;
}

// Only ever called from the main thread (WinMain's teardown), which is the
// only thread allowed to destroy an SDL window.
void HwShutdown() { HwShutdownInternal(true); }

bool HwIsActive() { return g_hw_active && g_gl_ready; }

// An OpenGL context can only be current on one thread at a time. The startup
// probe runs on the main thread and must hand the context back, or every GL
// call from the core thread silently does nothing - which is what made
// glCheckFramebufferStatus return 0 and the Dreamcast core draw into an
// invalid FBO and crash.
void HwReleaseCurrent()
{
	if (g_gl_ready) SDL_GL_MakeCurrent(g_gl_window, NULL);
}

bool HwMakeCurrent()
{
	if (!g_gl_ready) return false;
	if (SDL_GL_GetCurrentContext() == g_gl_ctx) return true;

	if (!SDL_GL_MakeCurrent(g_gl_window, g_gl_ctx))
	{
		HwLog("SDL_GL_MakeCurrent falhou nesta thread (%s) - reestabelecendo contexto", SDL_GetError());
		SDL_GL_MakeCurrent(g_gl_window, NULL);
		if (!SDL_GL_MakeCurrent(g_gl_window, g_gl_ctx))
		{
			// The old context is unreachable (both attempts above failed), so
			// there is no context left to call context_destroy() through - a
			// dead context can't make any GL call, notification included.
			// What we CAN and must do is tell the core about the replacement
			// context HwInit() is about to build, the same way a deliberate
			// context loss does via HwContextReset(): without this the core
			// never learns its GL objects (shaders, VBOs, its own textures)
			// belonged to a context that no longer exists, and keeps issuing
			// calls against them instead of rebuilding.
			g_context_live = false;

			// HwShutdown() unconditionally memset()s g_hw_cb (and clears
			// g_hw_active) - save the callback struct first, or the
			// context_reset check right below always sees a wiped-out
			// struct and the notification this whole branch exists for can
			// never fire, silently leaving the core rendering against a
			// dead context forever.
			struct retro_hw_render_callback saved_cb = g_hw_cb;

			// Keep the window: this runs on the core thread, and destroying
			// (or recreating) an SDL window off the main thread is not
			// supported - see HwInit's own comment. Only the context is
			// rebuilt, which is all that actually went bad here.
			HwShutdownInternal(false);
			if (HwInitWithProfile(saved_cb.context_type == RETRO_HW_CONTEXT_OPENGL_CORE,
			                      saved_cb.version_major, saved_cb.version_minor) &&
			    SDL_GL_MakeCurrent(g_gl_window, g_gl_ctx))
			{
				g_hw_cb = saved_cb;
				g_hw_active = true;
				if (g_hw_cb.context_reset)
				{
					g_hw_cb.context_reset();
					g_context_live = true;
					HwLog("contexto reconstruido apos falha de SDL_GL_MakeCurrent; context_reset entregue ao core");
				}
				return true;
			}
			return false;
		}
	}
	return true;
}

static int g_gl_probe_result = -1;

bool HwIsAvailable()
{
	if (g_gl_probe_result < 0) g_gl_probe_result = HwInit() ? 1 : 0;
	return g_gl_probe_result != 0;
}

bool HwGlProbed()
{
	// Never creates anything. If the probe has not run yet, assume no GL: a
	// software plugin is slow but always works, while a GL plugin without a
	// context hangs the core.
	return g_gl_probe_result > 0;
}

static unsigned long g_fb_queries = 0;   // diagnostics: how often the core asked
static uintptr_t HwGetCurrentFramebuffer(void)
{
	g_fb_queries++;
	return (uintptr_t)g_fbo;
}

static retro_proc_address_t HwGetProcAddress(const char* sym)
{
	return (retro_proc_address_t)GlProc(sym);
}

bool HwSetRenderCallback(struct retro_hw_render_callback* cb)
{
	if (!cb) return false;

	// Only the OpenGL families are servable here. Refusing the rest is not a
	// limitation we can paper over: a Vulkan core needs a Vulkan device.
	if (cb->context_type != RETRO_HW_CONTEXT_OPENGL &&
		cb->context_type != RETRO_HW_CONTEXT_OPENGL_CORE &&
		cb->context_type != RETRO_HW_CONTEXT_OPENGLES2 &&
		cb->context_type != RETRO_HW_CONTEXT_OPENGLES3)
	{
		HwLog("core pediu contexto tipo %d - nao suportado", (int)cb->context_type);
		return false;
	}

	const bool want_core = (cb->context_type == RETRO_HW_CONTEXT_OPENGL_CORE);
	if (!HwInitWithProfile(want_core, cb->version_major, cb->version_minor)) return false;
	if (!HwMakeCurrent()) return false;

	// A core may ask again after its context is already up - melonDS does,
	// from retro_run, once it reads its OpenGL option - and then sets its GL
	// renderer up only in the context_reset that it expects to follow (as
	// RetroArch reinitialises the context then). Accepting without that left
	// melonDS running at full speed drawing nothing: a black screen. The reset
	// is handed back before the next frame (HwRedeliverResetIfPending).
	if (g_context_live)
	{
		g_reset_redeliver = true;
		HwLog("core pediu render por hardware de novo com o contexto ativo; context_reset sera reenviado");
	}

	g_hw_cb = *cb;

	cb->get_current_framebuffer = HwGetCurrentFramebuffer;
	cb->get_proc_address = HwGetProcAddress;

	g_hw_active = true;
	HwLog("hardware render aceito (tipo=%d, depth=%d, stencil=%d, origem=%s)",
		(int)cb->context_type, cb->depth ? 1 : 0, cb->stencil ? 1 : 0,
		cb->bottom_left_origin ? "bottom-left" : "top-left");
	return true;
}

bool HwEnsureSurface(unsigned width, unsigned height)
{
	if (!g_gl_ready || width == 0 || height == 0) return false;
	if (g_fbo && width == g_surface_w && height == g_surface_h) return true;

	if (!HwMakeCurrent()) return false;

	if (g_fbo) { p_glDeleteFramebuffers(1, &g_fbo); g_fbo = 0; }
	if (g_depth_rb) { p_glDeleteRenderbuffers(1, &g_depth_rb); g_depth_rb = 0; }
	if (g_color_tex) { glDeleteTextures(1, &g_color_tex); g_color_tex = 0; }

	glGenTextures(1, &g_color_tex);
	glBindTexture(GL_TEXTURE_2D, g_color_tex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)width, (GLsizei)height,
		0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

	p_glGenFramebuffers(1, &g_fbo);
	p_glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
	p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
		GL_TEXTURE_2D, g_color_tex, 0);

	if (g_hw_cb.depth && p_glGenRenderbuffers && p_glBindRenderbuffer &&
		p_glRenderbufferStorage && p_glFramebufferRenderbuffer)
	{
		p_glGenRenderbuffers(1, &g_depth_rb);
		p_glBindRenderbuffer(GL_RENDERBUFFER, g_depth_rb);
		p_glRenderbufferStorage(GL_RENDERBUFFER,
			g_hw_cb.stencil ? GL_DEPTH24_STENCIL8 : GL_DEPTH_COMPONENT24,
			(GLsizei)width, (GLsizei)height);
		p_glFramebufferRenderbuffer(GL_FRAMEBUFFER,
			g_hw_cb.stencil ? GL_DEPTH_STENCIL_ATTACHMENT : GL_DEPTH_ATTACHMENT,
			GL_RENDERBUFFER, g_depth_rb);
	}

	GLenum status = p_glCheckFramebufferStatus(GL_FRAMEBUFFER);
	if (status != GL_FRAMEBUFFER_COMPLETE)
	{
		// Status 0 is not "incomplete": the spec returns it when the call
		// itself errored, which almost always means no context is current on
		// this thread.
		HwLog("FBO %s (0x%04X) em %ux%u, glGetError=0x%04X",
			status == 0 ? "sem contexto valido" : "incompleto",
			status, width, height, glGetError());
		p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
		if (g_fbo) { p_glDeleteFramebuffers(1, &g_fbo); g_fbo = 0; }
		if (g_depth_rb) { p_glDeleteRenderbuffers(1, &g_depth_rb); g_depth_rb = 0; }
		if (g_color_tex) { glDeleteTextures(1, &g_color_tex); g_color_tex = 0; }
		g_surface_w = 0;
		g_surface_h = 0;
		return false;
	}

	glViewport(0, 0, (GLsizei)width, (GLsizei)height);

	g_surface_w = width;
	g_surface_h = height;
	HwLog("superficie %ux%u pronta", width, height);
	return true;
}

// KARAMELO_GL_DEBUG=1: the driver's own explanation of every GL error, in
// karamelo.log (KHR_debug, first 40 messages). A "GL_INVALID_OPERATION and a
// black screen" becomes the exact call and reason.
typedef void (APIENTRY *KmGlDebugProc)(unsigned source, unsigned type, unsigned id, unsigned severity,
                                       int length, const char* message, const void* user);
typedef void (APIENTRY *KmGlDebugMessageCallback)(KmGlDebugProc cb, const void* user);
static void APIENTRY HwGlDebugLog(unsigned source, unsigned type, unsigned id, unsigned severity,
                                  int length, const char* message, const void* user)
{
	(void)source; (void)length; (void)user;
	static int s_count = 0;
	if (type == 0x8251 /* GL_DEBUG_TYPE_OTHER */ && severity == 0x826B /* NOTIFICATION */) return;
	if (++s_count > 40) return;
	HwLog("GL debug: tipo=0x%x id=%u sev=0x%x %s", type, id, severity, message ? message : "");
}
static void HwInstallGlDebug()
{
	static bool s_done = false;
	const char* env = getenv("KARAMELO_GL_DEBUG");
	if (s_done || !env || env[0] != '1') return;
	s_done = true;
	KmGlDebugMessageCallback cb = (KmGlDebugMessageCallback)GlProc("glDebugMessageCallback");
	if (!cb) { HwLog("GL debug: glDebugMessageCallback indisponivel"); return; }
	glEnable(0x92E0 /* GL_DEBUG_OUTPUT */);
	glEnable(0x8242 /* GL_DEBUG_OUTPUT_SYNCHRONOUS */);
	cb(HwGlDebugLog, NULL);
	HwLog("GL debug ligado");
}

void HwGetSurfaceSize(unsigned* w, unsigned* h)
{
	if (w) *w = g_surface_w;
	if (h) *h = g_surface_h;
}

void HwRedeliverResetIfPending()
{
	if (!g_reset_redeliver) return;
	g_reset_redeliver = false;
	HwContextReset();
}

void HwContextReset()
{
	if (!g_hw_active || !g_gl_ready) return;
	if (!HwMakeCurrent()) return;

	if (g_hw_cb.context_reset)
	{
		HwInstallGlDebug();
		g_hw_cb.context_reset();
		g_context_live = true;
		HwLog("context_reset entregue ao core");
	}
}

// Unlike HwMakeCurrent(), never recovers a failed bind by rebuilding the
// context and handing it back to the core via context_reset(). HwContextDestroy
// runs during teardown, where the thread that owned this context may have
// just been force-terminated (CoreShutdown()'s TerminateThread fallback after
// a core's own thread missed its graceful-stop timeout) without ever
// releasing it - wglMakeCurrent then fails here because Windows still
// considers the context current on that now-dead thread. HwMakeCurrent()'s
// normal recovery would rebuild a fresh context and call context_reset() (and
// this function would then call context_destroy() right after) on a core
// whose own thread no longer exists to service either callback - observed in
// practice as an indefinite hang (PCSX2/LRPS2), not a crash, so no exception
// handler catches it. If the context cannot be bound, there is nothing safe
// left to clean up through it: skip the GL deletes below rather than
// resurrect a context just to immediately call back into a dead core. HwInit()
// always creates a brand-new GL context on the next core load regardless
// (never reuses g_gl_ctx), so the old, now-unbindable one is simply leaked -
// one dead context handle, not a hang.
static bool HwMakeCurrentForTeardown()
{
	if (!g_gl_ready) return false;
	if (SDL_GL_GetCurrentContext() == g_gl_ctx) return true;
	return SDL_GL_MakeCurrent(g_gl_window, g_gl_ctx);
}

#ifndef _WIN32
#include <signal.h>
#include <setjmp.h>
static thread_local sigjmp_buf s_hw_sig_env;
static thread_local bool s_hw_sig_active = false;
typedef void (*hw_sig_fn_t)(int);
static void HwSigHandler(int sig)
{
	if (s_hw_sig_active)
	{
		s_hw_sig_active = false;
		siglongjmp(s_hw_sig_env, 1);
	}
	signal(sig, SIG_DFL);
	raise(sig);
}
#endif

static bool g_skip_context_destroy = false;

void HwSetSkipContextDestroy(bool skip)
{
	g_skip_context_destroy = skip;
}

void HwContextDestroy()
{
	if (!g_hw_active) return;

	if ((g_skip_context_destroy) && g_context_live && g_hw_cb.context_destroy)
	{
		HwLog("pulando context_destroy - core marcado para pular ou gerenciado externamente");
	}
	else if (g_context_live && HwMakeCurrentForTeardown())
	{
		if (g_hw_cb.context_destroy)
		{
#ifndef _WIN32
			s_hw_sig_active = true;
			struct sigaction new_sa = {}, old_segv_sa = {}, old_bus_sa = {};
			new_sa.sa_handler = HwSigHandler;
			sigemptyset(&new_sa.sa_mask);
			new_sa.sa_flags = 0;
			sigaction(SIGSEGV, &new_sa, &old_segv_sa);
			sigaction(SIGBUS, &new_sa, &old_bus_sa);
			if (sigsetjmp(s_hw_sig_env, 1) == 0)
			{
				g_hw_cb.context_destroy();
			}
			else
			{
				HwLog("excecao dentro do context_destroy do core - ignorada");
			}
			s_hw_sig_active = false;
			sigaction(SIGSEGV, &old_segv_sa, NULL);
			sigaction(SIGBUS, &old_bus_sa, NULL);
#else
			__try { g_hw_cb.context_destroy(); }
			__except (EXCEPTION_EXECUTE_HANDLER)
			{
				HwLog("excecao dentro do context_destroy do core - ignorada");
			}
#endif
		}
	}
	if (HwMakeCurrentForTeardown())
	{
		if (g_fbo && p_glDeleteFramebuffers) { p_glDeleteFramebuffers(1, &g_fbo); }
		if (g_depth_rb && p_glDeleteRenderbuffers) { p_glDeleteRenderbuffers(1, &g_depth_rb); }
		if (g_color_tex) { glDeleteTextures(1, &g_color_tex); }
		if (g_down_fbo && p_glDeleteFramebuffers) { p_glDeleteFramebuffers(1, &g_down_fbo); }
		if (g_down_tex) { glDeleteTextures(1, &g_down_tex); }
	}
	// Always clear GL object IDs even when HwMakeCurrentForTeardown() failed so a
	// subsequent load never reuses stale FBO handles from a dead/lost context.
	g_fbo = 0; g_depth_rb = 0; g_color_tex = 0;
	g_surface_w = 0; g_surface_h = 0;
	g_down_fbo = 0; g_down_tex = 0; g_down_w = 0; g_down_h = 0;
	g_context_live = false;
	g_reset_redeliver = false;
	g_hw_active = false;
	memset(&g_hw_cb, 0, sizeof(g_hw_cb));
}

bool HwReadPixels(uint32_t* dest, unsigned width, unsigned height)
{
	if (!g_gl_ready || !g_fbo || !dest) return false;
	if (width == 0 || height == 0) return false;
	if (width > g_surface_w || height > g_surface_h)
	{
		if (!HwEnsureSurface(width, height)) return false;
	}
	if (!HwMakeCurrent()) return false;

	p_glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);

	// BGRA lands as 0x00RRGGBB in a little-endian uint32, which is exactly the
	// layout the rest of the pipeline and the DIB section expect.
	// A core can leave a pixel-pack buffer (PBO) bound - melonDS does, for
	// its own reads. glReadPixels then takes `dest` as an offset into that
	// buffer, fails with GL_INVALID_OPERATION ("Invalid PBO operation") and
	// copies nothing: a black screen while the game ran fine underneath.
	// Unbound for our read and put back after, so the core's state is as it
	// left it.
	typedef void (APIENTRY *KmGlBindBuffer)(GLenum target, GLuint buffer);
	KmGlBindBuffer bind_buffer = (KmGlBindBuffer)GlProc("glBindBuffer");
	GLint pack_pbo = 0;
	glGetIntegerv(0x88ED /* GL_PIXEL_PACK_BUFFER_BINDING */, &pack_pbo);
	if (pack_pbo && bind_buffer) bind_buffer(0x88EB /* GL_PIXEL_PACK_BUFFER */, 0);

	glPixelStorei(GL_PACK_ALIGNMENT, 4);
	glPixelStorei(GL_PACK_ROW_LENGTH, 0);
	glPixelStorei(GL_PACK_SKIP_ROWS, 0);
	glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
	glReadPixels(0, 0, (GLsizei)width, (GLsizei)height,
		GL_BGRA_EXT, GL_UNSIGNED_BYTE, dest);

	if (pack_pbo && bind_buffer) bind_buffer(0x88EB /* GL_PIXEL_PACK_BUFFER */, (GLuint)pack_pbo);

	// Diagnostics for a core whose frames come back black: whether it asks
	// for our framebuffer at all, and any GL error left pending.
	{
		static unsigned long s_reads = 0;
		s_reads++;
		if (s_reads == 60 || s_reads == 600)
		{
			const GLenum err = glGetError();
			uint32_t acc = 0;
			for (unsigned y = 0; y < height; y += 8)
				for (unsigned x = 0; x < width; x += 8)
					acc |= dest[(size_t)y * width + x] & 0x00FFFFFFu;
			HwLog("diag leitura %lu: fbo=%u pedidos_fbo=%lu glError=0x%x imagem=%s pbo_do_core=%d superficie=%ux%u",
				s_reads, (unsigned)g_fbo, g_fb_queries, (unsigned)err, acc ? "com conteudo" : "preta",
				(int)pack_pbo, g_surface_w, g_surface_h);
		}
	}

	// glReadPixels always returns rows starting at the bottom of the target.
	// When the core rendered with a bottom-left origin (the GL default, and
	// what mupen64plus reports) that data is upside down relative to our
	// top-down framebuffer, so it has to be flipped. The condition was
	// inverted here, which would have put the whole picture on its head.
	if (g_hw_cb.bottom_left_origin)
	{
		for (unsigned y = 0; y < height / 2; y++)
		{
			uint32_t* a = dest + (size_t)y * width;
			uint32_t* b = dest + (size_t)(height - 1 - y) * width;
			std::swap_ranges(a, a + width, b);
		}
	}

	return true;
}

// ---------------------------------------------------------------------------
// Scaled read-back (see hw_render.h). A second framebuffer at the target size;
// glBlitFramebuffer with GL_LINEAR does the scaling on the GPU, and the normal
// read-back path (PBO guard, flip) then reads that one.

bool HwReadPixelsScaled(uint32_t* dest, unsigned src_w, unsigned src_h, unsigned dst_w, unsigned dst_h)
{
	if (!g_gl_ready || !g_fbo || !dest || !dst_w || !dst_h) return false;
	if (!HwMakeCurrent()) return false;
	typedef void (APIENTRY *KmGlBlitFramebuffer)(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum);
	KmGlBlitFramebuffer blit_fn = (KmGlBlitFramebuffer)GlProc("glBlitFramebuffer");
	if (!blit_fn) return false;

	GLint prev_tex = 0;
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev_tex);
	if (!g_down_fbo || g_down_w != dst_w || g_down_h != dst_h)
	{
		if (g_down_fbo) { p_glDeleteFramebuffers(1, &g_down_fbo); g_down_fbo = 0; }
		if (g_down_tex) { glDeleteTextures(1, &g_down_tex); g_down_tex = 0; }
		glGenTextures(1, &g_down_tex);
		glBindTexture(GL_TEXTURE_2D, g_down_tex);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)dst_w, (GLsizei)dst_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
		p_glGenFramebuffers(1, &g_down_fbo);
		p_glBindFramebuffer(GL_FRAMEBUFFER, g_down_fbo);
		p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_down_tex, 0);
		glBindTexture(GL_TEXTURE_2D, (GLuint)prev_tex);
		if (p_glCheckFramebufferStatus && p_glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		{
			p_glDeleteFramebuffers(1, &g_down_fbo); g_down_fbo = 0;
			glDeleteTextures(1, &g_down_tex); g_down_tex = 0;
			return false;
		}
		g_down_w = dst_w;
		g_down_h = dst_h;
		HwLog("reducao na GPU: %ux%u -> %ux%u (imagem inteira, sem corte)", src_w, src_h, dst_w, dst_h);
	}

	// glBlitFramebuffer is clipped by GL_SCISSOR_TEST — disable temporarily and restore
	GLboolean scissor_was_on = glIsEnabled(GL_SCISSOR_TEST);
	if (scissor_was_on) glDisable(GL_SCISSOR_TEST);

	p_glBindFramebuffer(0x8CA8 /* GL_READ_FRAMEBUFFER */, g_fbo);
	p_glBindFramebuffer(0x8CA9 /* GL_DRAW_FRAMEBUFFER */, g_down_fbo);
	blit_fn(0, 0, (GLint)src_w, (GLint)src_h, 0, 0, (GLint)dst_w, (GLint)dst_h, GL_COLOR_BUFFER_BIT, GL_LINEAR);

	if (scissor_was_on) glEnable(GL_SCISSOR_TEST);

	// Read the scaled copy through the normal path, which reads g_fbo: swap
	// it in for the read, then put the core's framebuffer back.
	const GLuint core_fbo = g_fbo;
	const unsigned sw = g_surface_w, sh = g_surface_h;
	g_fbo = g_down_fbo; g_surface_w = dst_w; g_surface_h = dst_h;
	const bool ok = HwReadPixels(dest, dst_w, dst_h);
	g_fbo = core_fbo; g_surface_w = sw; g_surface_h = sh;
	p_glBindFramebuffer(GL_FRAMEBUFFER, g_fbo);
	return ok;
}
