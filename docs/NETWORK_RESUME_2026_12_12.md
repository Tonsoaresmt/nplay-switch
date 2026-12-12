# Queda no meio do episodio e ponto de retomada — 0.12.65 publicada

Data: 12/12/2026. Base `9d2eb7b`, runtime publicado .64 em `0a2fcff`.
Checkout `.codex-tmp/switch-access-expiry`, branch `codex/switch-player-hardening`.
Usuario relatou queda somente no Switch, ausencia de recuperacao automatica e
"Tentar novamente" reiniciando o episodio. Pediu investigar e corrigir. Sem
obra/episodio/trace atual: nao atribuir causa fisica de Wi-Fi a estas lacunas.

## Falhas reproduzidas

- `node tools/test_network_resume.mjs --baseline-064`: supervisor C publicado
  encerra a recuperacao depois de quatro falhas de renovacao, mesmo que a
  rede volte nas tentativas seguintes. Outra ramificacao tentava alternativa
  na segunda reabertura; a ausencia de alternativa podia encerrar a fonte atual.
- `node tools/test_completed_resume.mjs --baseline-064`: trecho real da entrada
  descarta o ponto local quando sai do supervisor. Retry le o servidor e aplica
  a regra de replay `completed -> zero`. Com ponto local3060 e resposta remota
  zerada/concluida, a base inicia em0. Negativo falha, nao e teste verde.
- A tela de fonte sequencial sem retomada aceitava reiniciar em0 apos4s SEM
  confirmacao, embora exibisse o botao A. Esse default foi retirado.

## Correcoes

1. Checkpoint pertence a uma unica chamada de entrada/episodio e conserva
   posicao mostrada e pausa. Em retry ele vence o progresso remoto atrasado ou
   concluido; nao repete GET desnecessario nem o dialogo de retomada. Uma nova
   obra/chamada comeca sem esse estado. Zero confirmado por seek e valido.
2. Preservada a protecao de zero/ausencia de quadro ja existente no supervisor.
   Seek confirmado continua podendo voltar, inclusive a zero; MP4 com seek
   interno tambem conserva a posicao menor escolhida. Um piso monotonico para
   qualquer timestamp menor foi descartado na revisao: impediria esse seek
   interno legitimo. Erro nunca vira EOF nem marca conclusao artificial.
3. Apos ter mostrado video, fonte R2 com SID conhecido tem ate12 tentativas
   de refresh numa janela compartilhada de120s por interrupcao, com esperas
   1/2/4/8s e cancelamento por B/toque. Tempo de request entra na janela; uma
   chamada iniciada antes do limite ainda obedece seu timeout cooperativo.
   Janela nao e reiniciada a cada tentativa sem quadro.30s de reproducao estavel
   restauram o orcamento. Abertura inicial e HOME/sono mantem seus guards.
4. Queda local no meio do video nao procura outra fonte automaticamente e nao
   termina porque nao ha alternativa. Mantem a fonte atual e limpa SOMENTE os
   sockets ociosos depois de todos os workers internos terem encerrado.
5. Outros callbacks de admissao conservam o limite por chamada existente de4;
   nao estendemos repeticao de POST sem contrato de refresh seguro. R2 com
   sessao404 pode admitir uma vez pelo API existente; resultado ambiguo de
   admissao continua terminal para retry automatico. Sem idempotencia no servidor,
   repetir esse POST indiscriminadamente nao e uma recuperacao segura.
6. Auth/plano/quota/rate limit e certificado TLS nao entram na janela longa.
   TLS peer/host/CA permanecem verificados. Cancelamento continua saida do usuario.
7. Fonte sequencial sem suporte nao reinicia mais sozinha depois de4s. A/toque
   explicitos ainda podem iniciar do zero numa abertura nova. Em retry com ponto
   local valido, fonte sem retomada e recusada preservando-o; nao fabricamos seek
   nem pulamos bytes de um fluxo nao seekable. Sid aberto e fechado nessa saida.

## Provas e limites

- `test_network_resume`: supervisor real extraido; seis renovacoes falham e a
  setima retoma no3060 sem input; segunda reabertura sem alternativa conserva
  fonte; queda persistente respeita janela/quantidade; negativa terminal e B
  encerram; admissao sem refresh conserva quatro tentativas. HTTP, pipeline e
  clock simulados. Tambem executa os guards anteriores de pausa/seek/HOME.
- `test_completed_resume`: trechos reais inicial/retry com JSON cJSON, resposta
  remota concluida/zero, R2 e remux com retomada, fonte sem retomada, seek zero,
  NaN e nova entrada sem heranca. Rede/UI simuladas.
- `test_playback_entry`: wrapper real, passagem do mesmo checkpoint entre
  tentativas, ausencia de GET em retry local e1000ciclos de ownership. API/player
  simulados. `test_playback_resolution` e `test_sleep_resume` passaram com
  pthreads reais, rede/SDL simuladas e contratos de admissao preservados.
- `test_episode_countdown`: autoplay de5s sem input permanece; fonte sequencial
  passa8s sem input e nunca reinicia em0; A/toque/B/Minus/quit conferidos.
- Novos testes positivos integrados ao validador. Baselines negativos sao
  separados dos positivos e nao servem como gate de publicacao.

Nao foram executados console fisico, NVTEGRA, modem/Wi-Fi real, conta/midia de
producao ou maratona. A causa de cada queda de conexao ainda depende de trace.
Fontes que nao oferecem retomada nao ganharam essa capacidade no cliente.
Queda persistente alem do orcamento e admissao ambigua ainda podem exigir escolha;
nessa mesma entrada o ponto fica preservado. Checkpoint e local em memoria desta
invocacao, nao uma nova persistencia offline entre reinicios do aplicativo.

## Artefatos

Investigacao adicional autorizada junto da publicacao em12/12: stress do
supervisor passou com12refresh bem-sucedidos seguidos de pipelines sem quadro,
overflow de Uint32, duas quedas separadas por31s de posicao apresentada e B
durante backoff. Posicao preservada e orcamento compartilhado conferidos.
Worker real ampliado para300casos/pthreads: TLS60/77 encerra e503 continua
recuperavel. Nenhuma mudanca adicional no runtime ou rebuild nessa revisao.
Bateria ampliada de publicacao: primeira parou por timeout10s em device_identity;
isolado inalterado passou em1973ms. Segunda parou no timeout acumulado20s dos
300casos do worker ampliado. Os mesmos casos foram separados em225UI +75TLS/HTTP
em processos distintos; delays/assertions/prazo20s de cada grupo preservados,
nenhum caso pulado. Focado passou. Terceira bateria completa em
`build/validate-0.12.65-publish-final3.log` APROVADA, exit0, completa SEM
SkipMediaFixtures. Mesmo NRO/hash antes e depois; nenhum rebuild posterior.
Backend publico consultado12/12: saudavel em `e7e34ed1`, igual ao
verificado na publicacao .64. Branch remota igual a base local9d2eb7b; latest.64.

.64 original preservada em `build/preserved-0.12.64-published/`, SHA
`d8eaaf47c36072fc25f471562300ec5cc081622345a9e4ce0840068295ac6d0d`.
Build ARM64 integral `make -B -j4`, com `-Werror`,
aprovado: `build/build-0.12.65-network-final.log`. Bateria completa aprovada com
`validate_release.ps1 -SkipBuild`, SEM `SkipMediaFixtures`:
`build/validate-0.12.65-network-final3.log`. Inclui55casos de midia real em6perfis,
HTTP local/FFmpeg, legendas, identidade, STOP e transicao de episodios. O backend
de contrato foi o checkout local `backend-session-fencing` em `1c60ef4f`, sem
alteracoes nem chamadas a conta/producao.

NRO final:24323919bytes, SHA256
`0b39a03e67a5d52f09bb579dcd0bda42433a3585f6846dd1f346a5b062193502`.
Hash conferido antes/depois da bateria. Nenhum rebuild depois dessa prova.
Sidecar local gerado; NRO e sidecar nao devem ser commitados.

A primeira bateria foi interrompida para preservar o seek interno para tras
durante a revisao. A segunda parou num warning de funcao de teste nao usada:
outro teste de legendas reutiliza o prefixo do mesmo harness. A definicao foi
isolada com `TEST_NETWORK_RECOVERY`, sem alterar o app/NRO; a terceira bateria
completa acima passou. As rodadas incompletas nao sao provas de aprovacao.
Sem mudanca de backend/conta/DB/R2/deploy. Publicacao .65 agora autorizada pelo
usuario; notas `docs/RELEASE_0_12_65.md`.

## Publicacao confirmada

v0.12.65 publica/latest, nao draft/prerelease, release479490377. Publicada em
12/12/2026 13:19:31UTC (10:19:31Brasilia). Tag no commit do build
`02949572fcf3a92064098d49cdda16b996511bec`; branch/tag enviados semforce.

O endpoint por tag retornou404 enquanto draft; listagem autenticada identificou
o ID, e a consulta por ID confirmou tag/commit/assets. Download integral do
draft conferido ANTES da promocao. Depois da promocao, APIlatest e download
integral publico SEMautenticacao confirmaram tamanho/hash/sidecar iguais ao NRO
validado. Provas ignoradas em `build/release-0.12.65-draft-check/` e
`build/release-0.12.65-public-check/`. Nenhum runtime/rebuild posterior. .63 draft
preservada. Atualizador pode detectar .65; isto nao substitui teste no console.

https://github.com/Tonsoaresmt/nplay-switch/releases/tag/v0.12.65

## Teste no Switch

1. No meio do mesmo episodio, interromper/restabelecer Wi-Fi e nao tocar no
   controle: conferir recuperacao no mesmo ponto e preservacao de pausa/faixas.
2. Repetir com queda persistente; se chegar ao retry, selecionar Tentar novamente
   e conferir ponto local mesmo se servidor estiver atrasado/concluido.
3. Fonte sem retomada nao pode comecar em0 sem escolha explicita. Seek manual
   para tras/zero, autoplay/episodio seguinte e replay concluido continuam validos.
4. Conservar versao, obra/T/E, origem e trace novo se falhar. Esta validacao local
   nao prova que o Wi-Fi do Switch deixou de cair.
