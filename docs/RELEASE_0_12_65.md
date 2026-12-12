# Nplay Switch 0.12.65

## Recuperacao no meio do episodio

- A reconexao de uma sessao R2 conhecida tenta recuperar automaticamente o
  video no mesmo ponto, com ate 12 renovacoes numa janela de 2 minutos.
  A espera aumenta gradualmente e pode ser cancelada pelo controle ou toque.
- "Tentar novamente" conserva o ponto local e a pausa nessa mesma abertura,
  mesmo quando o progresso do servidor esta atrasado ou indica concluido.
- Uma queda depois de iniciar o video conserva a fonte atual, sem depender
  de haver outra fonte disponivel. Conexoes ociosas antigas sao descartadas
  depois do encerramento dos workers.
- Fontes sem suporte a retomada deixam de reiniciar silenciosamente do zero
  depois de 4 segundos. A posicao e preservada; o cliente nao inventa seek
  em fontes que nao oferecem essa capacidade.

Mantidos autoplay, passagem entre episodios, seek para frente/tras, pausa,
selecao de faixas e verificacao de certificados. Erros de acesso, limite de
conta e certificado continuam sendo apresentados. Quedas persistentes podem
exigir uma nova tentativa; a recuperacao automatica tem limites.

## Validacao

Build ARM64 integral com -Werror e bateria completa no mesmo NRO, incluindo
55 cenarios de midia em 6 perfis, HTTP/FFmpeg local, 1087 blocos AAC,
legendas, identidade, encerramento e passagem de episodios. Novas regressoes
executam o supervisor C real: reconexao sem input, 12 reaberturas sem imagem,
duas quedas separadas por reproducao estavel, relogio com overflow e B durante
a espera. 300 casos do worker de recuperacao usam pthreads reais, inclusive
TLS60/77 terminal e HTTP503 recuperavel. Rede/renderizacao/clock dos novos
casos sao simulados.

Teste no Switch fisico, Wi-Fi, NVTEGRA e sessao longa ainda pendente. A versao
corrige falhas reproduzidas no cliente; a causa de cada queda de rede relatada
ainda depende de trace do console. Nenhuma alteracao de backend/conta/midia.

Para instalacao manual, substitua somente Nplay.nro e conserve as configuracoes
e a identidade do aparelho no SD.

Nplay.nro: 24323919 bytes

SHA256: 0b39a03e67a5d52f09bb579dcd0bda42433a3585f6846dd1f346a5b062193502
