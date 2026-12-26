// Um timbre: um ciclo da onda, somando harmônicos, já na maior força que o conjunto aguenta.
// Sem dependência do Arduino, para poder ser conferido no computador.
#pragma once
#include <math.h>
#include <stdint.h>

// Limites do conjunto MAX98357A (5 V, GAIN solto = 9 dB) + falante de 4 Ω / 3 W.
// Fundo de escala (32767) = 5,08 V de pico na saída.
//   pico 26000 = 4,0 V: abaixo do ponto em que o amplificador começa a ceifar.
//   eficaz 20400 = 3,16 V = 2,5 W em 4 Ω: abaixo dos 3 W do falante e do 1% de distorção da ficha técnica.
// Onda mais "cheia" entrega mais potência com o mesmo pico, por isso os dois limites valem juntos.
constexpr float PICO_MAXIMO   = 26000.0f;
constexpr float EFICAZ_MAXIMO = 20400.0f;

class Timbre {
 public:
  static constexpr int PONTOS = 256;

  // forca[0] é a fundamental, forca[1] o 2º harmônico e assim por diante.
  void montar(const float *forca, int quantos) {
    float pico = 0, soma2 = 0;
    for (int i = 0; i < PONTOS; i++) {
      float v = 0;
      for (int h = 0; h < quantos; h++) v += forca[h] * sinf(2 * (float)M_PI * (h + 1) * i / PONTOS);
      onda_[i] = v;
      if (fabsf(v) > pico) pico = fabsf(v);
      soma2 += v * v;
    }
    float eficaz = sqrtf(soma2 / PONTOS);
    float ganho = fminf(PICO_MAXIMO / pico, EFICAZ_MAXIMO / eficaz);
    for (float &v : onda_) v *= ganho;
  }

  // fase de 0.0 a 1.0 (um ciclo)
  float valor(float fase) const {
    float p = fase * PONTOS;
    int i = (int)p;
    float resto = p - i;
    return onda_[i % PONTOS] * (1 - resto) + onda_[(i + 1) % PONTOS] * resto;
  }

 private:
  float onda_[PONTOS];
};
