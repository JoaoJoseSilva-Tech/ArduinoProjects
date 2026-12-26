// Os toques da campainha, que podem ser escolhidos na página. Cada toque é uma lista de notas tocadas em sequência.
// Fundamentais entre 500 e 1000 Hz: idosos costumam ouvir mal os agudos, então a força fica abaixo de uns 3 kHz.
#pragma once
#include "timbre.h"

struct Nota {
  float freqHz;     // 0 = silêncio
  int duracaoMs;
  float fim;        // força no fim da nota: 1.0 sustenta, 0.2 vai sumindo como um sino
};

struct Toque {
  const char *id;    // guardado na flash: não mudar depois de usado
  const char *nome;  // aparece na página
  const float *harmonicos;
  int quantosHarmonicos;
  const Nota *notas;
  int quantasNotas;
  int repeticoes;
  uint8_t r, g, b;  // cor do anel
};

// Sino cheio: vários harmônicos, para sobrar som onde o falante pequeno rende mais.
constexpr float HARM_SINO[]     = {1.0f, 0.7f, -0.45f, 0.25f};  // o sinal negativo achata os picos e deixa mais força média
// Quase quadrada: só harmônicos ímpares, som de buzina.
constexpr float HARM_QUADRADA[] = {1.0f, 0.0f, 0.33f, 0.0f, 0.12f};

constexpr Nota NOTAS_DIMDOM[]  = {{784, 500, 0.9f}, {587, 900, 0.5f}, {0, 200, 1}};
constexpr Nota NOTAS_BIPES[]   = {{800, 250, 1}, {0, 100, 1}, {800, 250, 1}, {0, 100, 1}, {800, 250, 1}, {0, 450, 1}};
constexpr Nota NOTAS_BITONAL[] = {{650, 250, 1}, {900, 250, 1}};
constexpr Nota NOTAS_TRINADO[] = {{800, 25, 1}, {1000, 25, 1}};

#define QTD(v) ((int)(sizeof(v) / sizeof((v)[0])))
constexpr Toque TOQUES[] = {
  {"dimdom",   "Dim-dom",   HARM_SINO,     QTD(HARM_SINO),     NOTAS_DIMDOM,  QTD(NOTAS_DIMDOM),  2,  0,   0,   255},
  {"bipes",    "Bipes",     HARM_QUADRADA, QTD(HARM_QUADRADA), NOTAS_BIPES,   QTD(NOTAS_BIPES),   2,  0,   255, 0},
  {"dois-tons","Dois tons", HARM_QUADRADA, QTD(HARM_QUADRADA), NOTAS_BITONAL, QTD(NOTAS_BITONAL), 6,  255, 160, 0},
  {"telefone", "Telefone antigo (o mais forte)", HARM_QUADRADA, QTD(HARM_QUADRADA), NOTAS_TRINADO, QTD(NOTAS_TRINADO), 50, 180, 0,   255},
};

// Gera o som amostra por amostra. A fase continua entre as notas e a força muda aos poucos, para não estalar.
class Sintetizador {
 public:
  explicit Sintetizador(int taxaHz) : taxa_(taxaHz) {}

  // Força (0 a 1) que a nota pede na amostra k de um total.
  static float envelope(const Nota &nota, int k, int total) {
    return nota.freqHz <= 0 ? 0.0f : 1.0f + (nota.fim - 1.0f) * k / total;
  }

  float proxima(const Timbre &timbre, const Nota &nota, float forcaPedida) {
    const float passo = 1000.0f / (4 * taxa_);  // vai de 0 a 1 em 4 ms
    if (forca_ < forcaPedida) forca_ = fminf(forca_ + passo, forcaPedida);
    else                      forca_ = fmaxf(forca_ - passo, forcaPedida);
    if (nota.freqHz > 0) freq_ = nota.freqHz;   // no silêncio, a última nota termina de sumir
    float v = timbre.valor(fase_) * forca_;
    fase_ += freq_ / taxa_;
    if (fase_ >= 1.0f) fase_ -= 1.0f;
    return v;
  }

 private:
  int taxa_;
  float fase_ = 0, forca_ = 0, freq_ = 800;
};
