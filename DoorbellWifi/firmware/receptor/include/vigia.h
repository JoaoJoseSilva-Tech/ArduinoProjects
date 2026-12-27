// Vigia: se o programa principal travar, mostra onde parou e reinicia a placa. Uma campainha não pode ficar travada.
#pragma once

void vigiaIniciar();
void vigiaEtapa(const char *nome);  // o loop() avisa o que vai fazer agora
