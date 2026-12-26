// Wi-Fi do receptor: guarda a rede da casa, conecta, reconecta e abre a rede própria quando precisa.
#pragma once
#include <Arduino.h>

enum class EstadoRede { CONFIGURAR, CONECTANDO, CONECTADO, SEM_REDE };  // SEM_REDE: tem rede salva, mas ela não responde
enum class Teste { NENHUM, ANDAMENTO, DEU_CERTO, FALHOU };              // resultado da última rede digitada na página

void redeIniciar();
void redeAtualizar();  // chamar sempre no loop()

EstadoRede redeEstado();
bool redePropriaAberta();        // a rede "Campainha-XXXX" está no ar?
String redeNome();               // Wi-Fi da casa que está salvo ("" se nenhum)
const String &redeSenhaDaCasa();  // só para o pareamento mandar ao emissor, cifrada. Nunca mostrar
String redeIp();                 // endereço na rede da casa ("" se não conectado)
const String &redeSenhaPropria();  // senha da rede "Campainha-XXXX", que também protege a página na rede da casa

// Experimenta uma rede nova. Só salva se conectar; se falhar, volta para a antiga.
void redeExperimentar(const String &nome, const String &senha);
Teste redeTeste();
const char *redeMotivoFalha();
