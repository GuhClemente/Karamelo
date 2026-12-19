# DSP de voz (biblioteca `voice_dsp`)

O tratamento do microfone do chat de voz do Netplay é uma biblioteca separada,
sem SDL e sem variáveis globais, para ser usada também como plugin de áudio no
Karamelo OS.

| Arquivo | Papel |
|---|---|
| `include/voice_dsp.h` | API em C (documentada no próprio cabeçalho). |
| `src/voice_dsp.cpp` | Implementação. Só usa a biblioteca padrão do C++17. |
| `src/voice_chat.cpp` | O chat: uma instância a 16 kHz, quadros de 320 amostras. |
| `tests/test_voice_dsp.cpp` | Testes da biblioteca (taxas, blocos, instâncias, estalos). |
| `tests/test_cloud_live.cpp` | Testes do chat (`VoiceChat_*`), que passam pela biblioteca. |

Licença: GPL-3.0, como o resto do Karamelo.

## A cadeia

1. **Cancelamento de eco** (NLMS, 4 ms de caminho de eco): tira do microfone o
   que sai das caixas de som. Precisa desse sinal como referência; sem ele, a
   etapa é pulada.
2. **Redução de ruído**:
   - *Strong*: passa-alta de ~100 Hz (ronco, pancadas no microfone), suavização
     do chiado e um ganho tipo Wiener a partir da relação sinal/ruído;
   - *Light*: abaixa o quadro quando ele está perto do ruído de fundo;
   - *Off*.
3. **Detector de voz**: energia e taxa de cruzamentos por zero. Fecha em silêncio
   entre as falas, segura 240 ms depois da última sílaba e abre e fecha com
   rampas de 2 e 4 ms.
4. **Ganho automático**: leva a fala a cerca de -18 dBFS, com limitador suave.

Tudo trabalha em quadros de 20 ms. Os ganhos são calculados uma vez por quadro e
**sempre aplicados em rampa** a partir do valor do quadro anterior: aplicados de
uma vez, cada mudança vira um estalo na fronteira do quadro.

## Usar

```c
VoiceDsp* dsp = voice_dsp_create(48000);       /* fora da thread de áudio */
VoiceDspConfig cfg;
voice_dsp_default_config(&cfg);

/* Plugin: blocos de qualquer tamanho; saída atrasada voice_dsp_latency() amostras */
voice_dsp_process(dsp, in, out, sidechain_or_NULL, nframes, &cfg);

/* Chat: um quadro de 20 ms, sem atraso */
voice_dsp_process_frame_s16(dsp, pcm, ref, &cfg, &vad_prob);

voice_dsp_destroy(dsp);
```

- Uma instância por canal ou por instância do plugin; elas não dividem estado.
- `voice_dsp_create` aloca; `voice_dsp_process` não aloca nem trava (pode rodar
  na thread de áudio). Trocar a taxa de amostragem = destruir e criar de novo.
- Mudar o `VoiceDspConfig` entre chamadas é seguro: ele é lido a cada quadro.
- Microfone mudo: chame `voice_dsp_reset_gate`, para a volta começar com a rampa.

## Taxas de amostragem

As constantes foram afinadas a 16 kHz. As que valem por quadro ficam como estão
(o quadro tem sempre 20 ms). As que valem por amostra mudam com a taxa: o filtro
passa-alta Butterworth de 2ª ordem (12 dB/oitava, corte em ~100 Hz), o filtro
passa-baixa IIR de 1 polo para suavização de chiado (~6,5 kHz escalado pela taxa),
o tamanho do cancelador de eco (4 ms), a taxa de cruzamentos por zero e o tamanho
das rampas. O AGC congela o ganho em silêncio/hangover (sem bombeamento de ruído)
e o limitador usa curva suave em `tanh` (-1 dBFS), com medidores atômicos lock-free.

O custo do cancelador de eco cresce com a taxa (192 coeficientes a 48 kHz). Sem
sinal de referência ele não roda.

## Plugin no Karamelo OS

O plugin é feito no repositório do Karamelo OS, com o [DPF](https://github.com/DISTRHO/DPF)
(licença ISC), que gera VST2, VST3, LV2 e CLAP do mesmo código. Ele copia
`include/voice_dsp.h` e `src/voice_dsp.cpp` deste repositório. Quem muda o DSP
muda aqui, roda os testes e depois atualiza a cópia de lá.
