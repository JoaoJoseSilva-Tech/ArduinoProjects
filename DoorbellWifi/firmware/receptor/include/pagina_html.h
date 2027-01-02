// A página que aparece no celular: HTML (estrutura), CSS (aparência) e JavaScript (conversa com o receptor).
// Fica inteira na flash e não usa nada da internet, porque na rede própria não há internet.
#pragma once
#include <Arduino.h>

const char PAGINA_HTML[] PROGMEM = R"html(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Campainha</title>
<style>
:root{--fundo:#f3f5f8;--cartao:#fff;--texto:#1b2430;--fraco:#566272;--linha:#b9c2ce;--cor:#1257b8;--ok:#176c36;--erro:#b3261e}
@media(prefers-color-scheme:dark){:root{--fundo:#12171e;--cartao:#1c232d;--texto:#eef2f7;--fraco:#a9b4c2;--linha:#4a5666;--cor:#8ab8ff;--ok:#7fd69a;--erro:#ffb4ab}}
*{box-sizing:border-box}
body{margin:0;background:var(--fundo);color:var(--texto);font:18px/1.45 system-ui,sans-serif}
main{max-width:520px;margin:0 auto;padding:20px 16px 40px}
h1{font-size:26px;margin:4px 0 16px}
h2{font-size:20px;margin:0 0 12px}
section{background:var(--cartao);border-radius:14px;padding:18px;margin-bottom:16px}
label{display:block;font-weight:600;margin:14px 0 6px}
select,input[type=text],input[type=password],button{width:100%;min-height:52px;font:inherit;border-radius:10px}
select,input[type=text],input[type=password]{padding:0 12px;border:1px solid var(--linha);background:var(--cartao);color:var(--texto)}
button{border:0;background:var(--cor);color:var(--cartao);font-weight:600;margin-top:16px;cursor:pointer}
button.leve{background:none;color:var(--cor);border:1px solid var(--cor)}
button:disabled{opacity:.55;cursor:default}
:focus-visible{outline:3px solid var(--cor);outline-offset:2px}
p{margin:0 0 8px}.fraco{color:var(--fraco);font-size:16px}.ok{color:var(--ok)}.erro{color:var(--erro)}
.opcao{display:flex;align-items:center;gap:12px;min-height:48px;margin:0;font-weight:400}.opcao input{width:24px;height:24px}
.dupla{display:flex;gap:12px}.dupla button{flex:1}
.marcar{display:flex;align-items:center;gap:10px;font-weight:400}.marcar input{width:24px;height:24px}
#endereco a{display:block;font-size:22px;font-weight:600;color:var(--cor);overflow-wrap:anywhere}
[hidden]{display:none!important}
</style>
</head>
<body>
<main>
<h1>Campainha</h1>
<section>
<h2>Situação</h2>
<p id="situacao" role="status">Carregando…</p>
<p id="endereco" class="fraco" hidden>Endereço desta página no Wi-Fi da casa (anote ou salve nos favoritos):<a id="linkIp"></a>Em alguns aparelhos, http://campainha.local também funciona.</p>
</section>
<section>
<h2>Botão do portão</h2>
<p id="botao">Carregando…</p>
<p><a href="/api/diario">Ver o diário da campainha</a></p>
<p id="parear" role="status" hidden></p>
<div id="perguntaPiscou" class="dupla" hidden>
<button id="piscou" type="button">Sim, piscou</button>
<button id="naoPiscou" class="leve" type="button">Não</button>
</div>
<button id="abrirParear" class="leve" type="button" disabled>Parear o botão</button>
<button id="cancelarParear" class="leve" type="button" hidden>Cancelar</button>
</section>
<section>
<h2>Toque</h2>
<div id="toques" role="radiogroup" aria-label="Toque"><p class="fraco">Carregando…</p></div>
<div class="dupla">
<button id="ouvir" class="leve" type="button" disabled>Ouvir</button>
<button id="usar" type="button" disabled>Usar este</button>
</div>
<p id="avisoToque" role="status" style="margin-top:14px" hidden></p>
<p class="fraco" style="margin-top:14px">“Ouvir” toca como no aperto de verdade: 3 vezes, uns 10 segundos. O volume é no botão da campainha.</p>
</section>
<section>
<h2>Wi-Fi da casa</h2>
<form id="form">
<label for="lista" style="margin-top:0">Rede</label>
<select id="lista"><option value="">Procurando redes…</option></select>
<button id="procurar" class="leve" type="button">Procurar de novo</button>
<div id="blocoOutra" hidden>
<label for="outra">Nome da rede</label>
<input id="outra" type="text" maxlength="32" autocapitalize="none" autocorrect="off" spellcheck="false">
</div>
<div id="blocoSenha">
<label for="senha">Senha do Wi-Fi</label>
<input id="senha" type="password" maxlength="63" autocomplete="off" autocapitalize="none" autocorrect="off" spellcheck="false">
<label class="marcar"><input id="ver" type="checkbox"> Mostrar a senha</label>
</div>
<button id="salvar" type="submit">Conectar</button>
<p id="aviso" role="alert" style="margin-top:14px" hidden></p>
</form>
<p class="fraco" style="margin-top:14px">Só aparecem redes de 2,4 GHz, que são as que a campainha usa.</p>
</section>
</main>
<script>
const $ = id => document.getElementById(id);
const OUTRA = '\u0000outra';       // opção "outra rede": nome impossível, não se confunde com uma rede real
let testando = false;              // esperando o resultado da rede que acabei de mandar
const prazo = () => AbortSignal.timeout(6000);  // desiste se a campainha não responder em 6 s

// Manda um comando ao receptor. O cabeçalho prova que o pedido saiu desta página.
async function mandar(caminho, dados) {
  const r = await fetch(caminho, {method: 'POST', headers: {'X-Campainha': '1'}, body: new URLSearchParams(dados), signal: prazo()});
  if (!r.ok) throw new Error(await r.text());
}
function avisar(texto, tipo) {
  $('aviso').hidden = !texto;
  $('aviso').textContent = texto || '';
  $('aviso').className = tipo || '';
}
function travar(sim) {
  if (!sim) testando = false;
  for (const id of ['salvar', 'procurar', 'lista', 'senha', 'outra']) $(id).disabled = sim;
  $('salvar').textContent = sim ? 'Conectando…' : 'Conectar';
}

// Pergunta a situação a cada 2 segundos.
async function atualizar() {
  try {
    const e = await (await fetch('/api/estado', {signal: prazo()})).json();
    const frases = {
      configurar: 'Ainda sem Wi-Fi. Escolha a rede da casa abaixo.',
      conectando: 'Conectando ao Wi-Fi…',
      conectado: 'Conectada em “' + e.rede + '”.',
      sem_rede: 'Não consigo entrar em “' + e.rede + '”. Continuo tentando. Se a rede ou a senha mudou, escolha de novo abaixo.'
    };
    $('situacao').textContent = frases[e.estado];
    $('situacao').className = e.estado === 'conectado' ? 'ok' : '';
    $('endereco').hidden = !e.ip;
    $('linkIp').textContent = $('linkIp').href = 'http://' + e.ip;
    mostrarBotao(e);
    if (testando && e.teste === 'deu_certo') {
      travar(false);
      $('senha').value = '';
      avisar('Pronto! Rede salva. Volte o celular para o Wi-Fi da casa e abra http://' + e.ip + (e.pareado ? ' Depois, pareie o botão de novo: ele ainda tem a rede antiga.' : ''), 'ok');
    } else if (testando && e.teste === 'falhou') {
      travar(false);
      avisar(e.motivo, 'erro');
    }
  } catch (erro) {
    $('situacao').className = '';
    $('situacao').textContent = testando
      ? 'O celular saiu da rede da campainha. Isso é normal. Volte para a rede dela para ver o resultado, ou abra http://campainha.local no Wi-Fi da casa.'
      : 'Sem contato com a campainha. Confira em qual Wi-Fi o celular está.';
  }
  setTimeout(atualizar, 2000);
}

// Botão do portão: último toque, bateria e pareamento.
let pareandoAqui = false;  // só mostra o resultado para quem começou o pareamento nesta tela
function haQuantoTempo(s) {
  return s < 60 ? 'há menos de 1 minuto' : s < 3600 ? 'há ' + Math.floor(s / 60) + ' min' : 'há ' + Math.floor(s / 3600) + ' h';
}
function mostrarBotao(e) {
  $('botao').textContent = !e.pareado ? 'Nenhum botão pareado ainda.'
    : 'Pareado. ' + (e.tocou_ha < 0 ? 'Nenhum toque desde que a campainha ligou.'
      : 'Último toque ' + haQuantoTempo(e.tocou_ha) + ', bateria em ' + (e.bateria / 1000).toFixed(2).replace('.', ',') + ' V.')
      + (e.reservas ? ' Toques que precisaram do caminho reserva até hoje: ' + e.reservas + '.' : '');
  const aberto = ['procurando', 'achado', 'enviando'].includes(e.parear);
  if (aberto) pareandoAqui = true;
  const frases = {
    procurando: 'Traga o botão para perto. Aperte e segure por 10 segundos, até ouvir 3 bipes. Faltam ' + e.restante + ' s.',
    achado: 'Achei um botão! A luz dele está piscando rápido?',
    enviando: 'Mandando os dados. Se der certo, a campainha toca sozinha.',
    deu_certo: 'Pronto! Botão pareado.',
    falhou: e.parear_motivo
  };
  const texto = pareandoAqui ? frases[e.parear] : '';
  $('parear').hidden = !texto;
  if ($('parear').textContent !== (texto || '')) $('parear').textContent = texto || '';
  $('parear').className = e.parear === 'deu_certo' ? 'ok' : e.parear === 'falhou' ? 'erro' : '';
  $('perguntaPiscou').hidden = e.parear !== 'achado';
  $('abrirParear').hidden = aberto;
  $('abrirParear').disabled = e.estado !== 'conectado';
  $('abrirParear').textContent = e.pareado ? 'Parear outro botão' : 'Parear o botão';
  $('cancelarParear').hidden = !aberto || e.parear === 'achado';
}
async function acaoParear(acao) {
  pareandoAqui = acao !== 'cancelar';
  try { await mandar('/api/parear', {acao}); }
  catch (erro) {
    $('parear').hidden = false;
    $('parear').className = 'erro';
    $('parear').textContent = 'A campainha não respondeu. Tente de novo.';
  }
}
$('abrirParear').onclick = () => acaoParear('abrir');
$('piscou').onclick = () => acaoParear('confirmar');
$('naoPiscou').onclick = () => acaoParear('cancelar');
$('cancelarParear').onclick = () => acaoParear('cancelar');

function escolheu() {
  const op = $('lista').selectedOptions[0];
  $('blocoOutra').hidden = op.value !== OUTRA;
  $('blocoSenha').hidden = op.dataset.aberta === '1';
}
async function procurar() {
  const antes = $('lista').value;
  $('procurar').disabled = true;
  $('lista').replaceChildren(new Option('Procurando redes…', ''));
  let redes = [];
  for (let vez = 0; vez < 30; vez++) {
    try {
      const r = await (await fetch('/api/redes', {signal: prazo()})).json();
      if (r.pronto) { redes = r.redes; break; }
    } catch (erro) { /* tenta de novo */ }
    await new Promise(ok => setTimeout(ok, 1000));
  }
  const opcoes = redes.map(r => {
    const op = new Option(r.nome + (r.sinal < -75 ? ' (sinal fraco)' : '') + (r.aberta ? ' (sem senha)' : ''), r.nome);
    op.dataset.aberta = r.aberta ? '1' : '';
    return op;
  });
  $('lista').replaceChildren(new Option(redes.length ? 'Escolha a rede' : 'Nenhuma rede encontrada', ''), ...opcoes, new Option('Outra rede…', OUTRA));
  if ([...$('lista').options].some(o => o.value === antes)) $('lista').value = antes;
  $('procurar').disabled = $('salvar').disabled;
  escolheu();
}

$('lista').onchange = escolheu;
$('procurar').onclick = procurar;
$('ver').onchange = () => { $('senha').type = $('ver').checked ? 'text' : 'password'; };

// Lista de toques: quem diz quais existem e qual está em uso é o receptor.
let emUso = '';
const marcado = () => document.querySelector('#toques input:checked')?.value || '';
function avisarToque(texto, tipo) {
  $('avisoToque').hidden = !texto;
  $('avisoToque').textContent = texto || '';
  $('avisoToque').className = tipo || '';
}
function mudouToque() {
  $('usar').disabled = !marcado() || marcado() === emUso;
  $('usar').textContent = marcado() && marcado() === emUso ? 'Em uso' : 'Usar este';
}
async function carregarToques() {
  try {
    const d = await (await fetch('/api/toques', {signal: prazo()})).json();
    emUso = d.escolhido;
    $('toques').replaceChildren(...d.toques.map(t => {
      const linha = document.createElement('label'), op = document.createElement('input');
      linha.className = 'opcao';
      op.type = 'radio'; op.name = 'toque'; op.value = t.id; op.checked = t.id === emUso;
      op.onchange = () => { avisarToque(''); mudouToque(); };
      linha.append(op, t.nome);
      return linha;
    }));
    $('ouvir').disabled = false;
    mudouToque();
  } catch (erro) { setTimeout(carregarToques, 3000); }
}
$('ouvir').onclick = async () => {
  $('ouvir').disabled = true;
  avisarToque('');
  try { await mandar('/api/ouvir', {id: marcado()}); }
  catch (erro) { avisarToque('Sem contato com a campainha. Tente de novo.', 'erro'); }
  setTimeout(() => { $('ouvir').disabled = false; }, 1000);  // dá para trocar de toque sem esperar o fim
};
$('usar').onclick = async () => {
  const id = marcado();
  try { await mandar('/api/toque', {id}); emUso = id; avisarToque('Toque salvo.', 'ok'); }
  catch (erro) { avisarToque('Não consegui salvar. Tente de novo.', 'erro'); }
  mudouToque();
};
$('form').onsubmit = async ev => {
  ev.preventDefault();
  const nome = $('lista').value === OUTRA ? $('outra').value : $('lista').value;
  const senha = $('blocoSenha').hidden ? '' : $('senha').value;
  if (!nome) return avisar('Escolha uma rede.', 'erro');
  if (senha && senha.length < 8) return avisar('A senha do Wi-Fi tem pelo menos 8 caracteres.', 'erro');
  avisar('Testando a rede. Leva até 20 segundos, e o celular pode sair da rede da campainha.');
  travar(true);
  try { await mandar('/api/rede', {nome, senha}); testando = true; }
  catch (erro) { travar(false); avisar(erro.message || 'Sem contato com a campainha.', 'erro'); }
};
atualizar();
carregarToques();
procurar();
</script>
</body>
</html>
)html";
