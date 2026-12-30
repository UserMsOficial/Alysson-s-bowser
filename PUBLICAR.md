# Distribuição oficial

O repositório público UserMsOficial/Alysson-s-bowser distribui o instalador pelo GitHub Releases. O link estável é https://github.com/UserMsOficial/Alysson-s-bowser/releases/latest/download/Alysson_Setup.exe.

A automação em .github/workflows/publicar.yml verifica o manifesto de dist/ e publica o instalador quando um commit em main altera dist/update.json. Não publique a chave privada no repositório.

## Nova versão

1. Atualize os campos build, version e notes de native/release.json antes de compilar. Aumente build a cada publicação. A versão visível pode permanecer a mesma. A tag inclui o número da compilação.
2. Na conta do editor que detém a chave original, execute node native/editor.cjs canal UserMsOficial/Alysson-s-bowser. Confira a impressão digital SHA-256 da chave pública antes de prosseguir. A chave de 1.1.0 tem a impressão 1d1620507c31c8560ef474913c1de92e0111f9eb141d9ad435a29e69fd67024b.
3. Execute bash native/compilar.sh e teste a compilação no Windows. Em seguida execute node native/editor.cjs assinar UserMsOficial/Alysson-s-bowser.
4. Copie de build/ para dist/ no repositório de distribuição somente Alysson.exe, Alysson_Setup.exe, canal.json, update.json e update.sig. Envie os cinco arquivos em um único commit. Confira o resultado no GitHub Actions e compare o hash do download com o manifesto.

O pacote de código-fonte não contém a chave privada. A chave de assinatura original deve ser preservada pelo editor. Uma chave nova não será aceita por clientes que já confiam na chave anterior. A assinatura do manifesto não substitui Authenticode.

A partir da compilação 10102, a manutenção interna troca somente Alysson.exe. A interface está incorporada nele. Para alterações no carregador, no componente de manutenção ou em outras dependências, planeje uma migração pelo instalador antes de publicar. Teste o ciclo de atualização no Windows com uma compilação anterior.

## Chave do canal a partir da compilação 10103

A impressão SHA-256 do blob público do Windows é 957959044c1ff6c8e3fe88dd7570f5c04823f510c540ba9c4e57de9c1db77560. Guarde a chave privada fora do repositório, com cópia de segurança em local protegido. Nunca a adicione aos commits, aos logs ou aos pacotes.

Para a publicação assistida, revise as mudanças em fonte/estavel, aumente o build, configure o segredo ALYSSON_KEY no repositório e execute o fluxo Preparar versão estável em main. O fluxo só permite publicar uma compilação superior à versão pública e verifica a assinatura antes da publicação. Para atualizar arquivos de suporte além de Alysson.exe, planeje uma migração por instalador.
