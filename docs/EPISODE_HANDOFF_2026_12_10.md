# Transicao entre episodios — candidato local 0.12.64

Data: 10/12/2026. Base `afc16fb`, checkout `.codex-tmp/switch-access-expiry`,
branch `codex/switch-player-hardening`. Pedido: investigar congelamento na
passagem automatica, preservando os fluxos que ja funcionam. Usuario informou
usar a ultima versao, sem numero, obra ou trace do incidente.

## Achados e correcoes

1. **STOP herdava cancelamento do progresso.** O renderer cancelava `cancel_io`
   apos 1200 ms e aguardava join. O worker usava esse mesmo token no STOP
   seguinte; o transporte rejeita pedidos cujo token ja esta cancelado antes
   de enviar HTTP. Assim, o encerramento exato podia nem chegar ao servidor.
   Agora o STOP tem token e fase proprios: ate 1200 ms para progresso e ate
   1200 ms para STOP a partir de sua observacao. Cada fase cancela apenas seu
   pedido. O join continua obrigatorio e a espera renderiza sem consumir B/A/
   quit destinados a tela seguinte. Nenhum thread foi destacado ou morto.
   Cancelamento de rede e cooperativo; esses budgets nao sao prazo absoluto
   para uma biblioteca/driver que nao respeite seu callback.
2. **Capas reativadas entre episodios.** `playback_memory_leave` retomava os
   workers de capas antes de conferir `g_playback_chain`. O guard impedia
   recarregar a Home, mas nao essas capas, que podiam competir com a proxima
   abertura. Agora o guard vem antes da retomada. Capas/catalogo voltam ao fim
   da cadeia. Nenhum teto de memoria, cache ou paralelismo aumentou.
3. **Finalizacao sincrona na UI.** Quando o progresso nao havia confirmado o
   item como concluido, `finalize_natural_playback` executava `api_mark_watched`
   no renderer, inclusive para HLS sem duracao. Agora um worker faz o mesmo
   unico POST, com o timeout anterior de conexao 3 s/total 6 s. Enquanto isso
   a UI anima e bombeia eventos, conservando-os para a proxima tela. O estado
   local so vira concluido apos resposta de sucesso. OOM na criacao da thread
   falha sem HTTP no renderer. Thread/stack/identidade permanecem vivos ate join.

O novo desenho de finalizacao reutiliza a tela de espera, sem mostrar uma
acao de cancelamento que ela nao executa. As telas de abertura continuam
mostrando seu cancelamento como antes.

## Provas locais

`node tools/test_episode_handoff.mjs --baseline` executa o worker e a espera
originais de `afc16fb`; falha esperada: progresso cancelado impede STOP.
`--baseline --memory-only` falha separadamente: capas retomam dentro da cadeia.
Estes comandos sao negativos; nao entram como aprovacao no validador.

`node tools/test_episode_handoff.mjs` executa C extraido do codigo atual,
incluindo worker, espera/join e finalizacao, com pthreads reais e HTTP/SDL
simulados. Cobre progresso lento, STOP lento, ambos, resposta normal, SID exato,
ausencia de SID, animacao na thread correta, finalizacao sucesso/falha/OOM e
100 retornos intermediarios sem reativar capas/catalogo. Gate positivo novo
integrado em `validate_release.ps1`.

Regressoes focadas de supervisor, started/mailbox, STOP/API, ordem de episodios,
contagem de 5 s com ZERO input e EOF/progresso passaram. A contagem automatica
nao esperava botao nos testes anteriores e continua sem esperar. As correcoes
nao retiram a preferencia `autoplayNext`, a validacao de checkpoint, os limites
de retry ou a distincao de EOF limpo, erro e saida do usuario.

## Outros pontos revisados e limites

- Falha ambigua de POST `/stream` continua exigindo confirmacao, pois repetir
  poderia criar outra sessao. Nao foi convertido erro em EOF nem pulado episodio.
- O caminho legado de preparacao/download e as rotinas de join do demux,
  legendas e AVIO ainda dependem de cancelamento cooperativo. Nao afirmar que
  qualquer espera no Switch foi eliminada.
- Ha um retorno na recusa do reinicio de fonte sequencial antes do player que
  nao envia STOP nessa propria ramificacao. Achado de inspecao, fora das tres
  correcoes comprovadas; merece teste de ownership dedicado antes de alterar.
- Sem obra/episodio/log atual nao e possivel atribuir o incidente fisico a um
  destes defeitos. Pthreads e simulacao nao homologam Horizon/NVTEGRA/audio/
  Wi-Fi nem maratona real de 60+ minutos.

## Artefatos e publicacao

Artefato .63 preservado antes de reconstruir em
`build/preserved-0.12.63-draft/`, incluindo NRO/ELF/NACP/sidecar. SHA256 do NRO:
`4f287b3a1df2b22900ba2eb79a719e5be943039c710ac13a02f9bc1f20271002`.
Esse artefato continua distinto do novo candidato .64 local. Nenhum backend,
conta, pacote R2, tag ou release foi alterado nesta rodada. NRO nao e commitado.
O contrato e conferido contra o checkout de backend `1c60ef4f`, somente leitura,
via `NPLAY_BACKEND_ROOT`: o caminho antigo `C:/iptv` estava vazio neste ambiente.
A implantacao desse backend nao foi verificada nesta rodada. A .64 conserva
as dependencias de protocolo da .63; nao promover sem essa verificacao.

Build ARM64 integral `make -B -j4` com `-Werror` passou. Validador FINAL completo
`tools/validate_release.ps1 -SkipBuild`, **sem** `-SkipMediaFixtures`, passou
exit 0 no mesmo NRO, SHA antes/depois identico. Inclui 55 cenarios de midia,
6 perfis/118 requests HTTP locais, 1087 blocos AAC/resampled, novo handoff,
TLS, legendas e simbolos ELF. CLI FFmpeg 8.1.1 nao equivale ao decoder
FFmpeg 7.1/NVTEGRA do console. `git diff --check` passou.

- Build: `build/build-0.12.64-handoff.log`.
- Suite final: `build/validate-0.12.64-handoff-final.log`.
- NRO: **24319823 bytes**, versao **0.12.64**.
- SHA256: `d8eaaf47c36072fc25f471562300ec5cc081622345a9e4ce0840068295ac6d0d`.
- Nenhuma mudanca de fonte/app nem rebuild depois dessa prova. Sidecar atualizado
  apos a validacao; NRO/sidecar nao commitados. Nao ha publicacao no atualizador.

A primeira suite (`build/validate-0.12.64-handoff.log`) parou em timeout de 10 s
ao iniciar a matriz de controles de busca. O teste isolado passou sem qualquer
mudanca de codigo/assertions/prazo; execucao cronometrada dos mesmos 200 mil
passos levou 219 ms. A suite FINAL inteira passou depois, inalterada. Isso
registra a intermitencia do ambiente sem classificar o primeiro run como verde.

## Roteiro fisico

1. Autoplay ligado: deixar tres episodios chegarem ao fim sem tocar no controle,
   incluindo virada de temporada; conferir destino correto e contagem de 5 s.
2. Autoplay desligado/B na contagem: permanecer na lista; painel permite voltar
   ao episodio anterior e pedir o seguinte sem perder a posicao salva.
3. Repetir com latencia/perda breve de Wi-Fi e observar as fases de finalizacao,
   sem apagar configuracoes. Conferir ponto, Historico, legendas e audio.
4. Se falhar, conservar versao, obra/T/E e traces novos: `sync/session-stop`,
   `sync/exit-cancel`, `sync/stop-cancel`, `sync/completion-finished`, eventos
   `episodes/next`, `episodes/opening-failed` e resumo terminal do demux.

## Publicacao autorizada e concluida

Depois do resumo local, usuario autorizou "okay sobe". API de saude confirmou
em producao `e7e34ed1e1578b7fc35d0155719348762e00776a`, igual ao main remoto e
descendente de `1c60ef4f` (10 commits adiante); rotas exata/new_session presentes
nesse codigo. Nenhum deploy ou reinicio foi necessario nesta publicacao.

Release [v0.12.64](https://github.com/Tonsoaresmt/nplay-switch/releases/tag/v0.12.64)
publica/latest, nao draft/prerelease, ID476782651, publicada em 10/12/2026
14:19:58 UTC (11:19:58 Sao Paulo). Tag/build aponta a
`0a2fcff3d53552344208c7ab787e000fe219e777`; branch/tag enviados atomicamente
sem force. Binarios nao entraram no Git.

Download integral do draft e publico SEM autenticao depois da promocao,
API latest e sidecar76B conferidos iguais ao NRO validado:24319823B/SHA
`d8eaaf47c36072fc25f471562300ec5cc081622345a9e4ce0840068295ac6d0d`.
Nenhum codigo do app/rebuild depois da validacao. A .64 supera o rascunho .63,
preservado e nao promovido. Publicacao permite deteccao pelo atualizador,
mas nao substitui o teste fisico descrito acima.
