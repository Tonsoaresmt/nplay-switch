# Nplay Switch 0.12.64

## Passagem entre episodios

- O fechamento da sessao anterior tem cancelamento separado do salvamento de
  progresso. Uma demora no salvamento nao impede o pedido de encerramento.
- A tela continua animada durante o encerramento e a confirmacao de episodio
  concluido. Mantidos o ponto salvo, a contagem automatica de 5 segundos e a
  preferencia de autoplay.
- As capas so retomam seus downloads ao sair da sequencia de episodios,
  reduzindo a disputa de rede e memoria durante a proxima abertura.

Inclui tambem as melhorias da 0.12.63: encerramento por sessao exata, protecao
contra respostas de identidade antiga ao voltar ao login, autorizacao do QR
sem cadastrar o celular, refinamentos de audio/quadros e legenda PT completa
quando disponivel, respeitando escolhas manuais.

## Validacao

Build ARM64 integral com -Werror e bateria completa aprovados no mesmo NRO:
55 cenarios de midia, 6 perfis, 118 requests HTTP locais, 1087 blocos AAC,
regressoes de autoplay/retomada/legendas/TLS e novos testes de encerramento
com pthreads reais e rede/renderizacao simuladas. Teste no Switch real,
NVTEGRA, Wi-Fi e maratona longa ainda pendente. Nao garante a causa de todo
travamento relatado sem o trace correspondente.

Backend compativel confirmado em producao em 10/12/2026: e7e34ed1, descendente
de 1c60ef4f, com encerramento exato e admissao por sessao nova. Nenhuma mudanca
de servidor, conta, quota ou pacote de midia nesta publicacao.

Para instalacao manual, substitua somente Nplay.nro e mantenha as configuracoes
e a identidade do aparelho no SD.

Nplay.nro: 24319823 bytes

SHA256: d8eaaf47c36072fc25f471562300ec5cc081622345a9e4ce0840068295ac6d0d
