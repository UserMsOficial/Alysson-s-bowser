# Alysson's Browser

Navegador para Windows x64 com WebView2, abas suspensas em segundo plano, perfis privados, favoritos e controles de privacidade.

**[Baixar o instalador para Windows x64](https://github.com/UserMsOficial/Alysson-s-bowser/releases/latest/download/Alysson_Setup.exe)** · [Notas das versões](https://github.com/UserMsOficial/Alysson-s-bowser/releases)

## Migração para a compilação 10103

A chave de assinatura das atualizações mudou. Quem usa a compilação 10102 ou anterior precisa executar o novo instalador uma vez. Salve o trabalho, feche todas as janelas do navegador e instale na mesma pasta, sem desinstalar. O perfil, os favoritos e as configurações ficam separados do aplicativo.

Em **Menu → Sobre e atualizações**, confira se a compilação é 10103 ou superior. A partir dessa instalação, o botão **Atualizar e reiniciar** utiliza o novo canal. O navegador confere a assinatura do manifesto e a integridade do executável antes de aplicar atualizações. O instalador não possui certificado Authenticode.

## Extensões

Abra a página da extensão na Chrome Web Store e use **Instalar extensão** na barra do Alysson. Confira as permissões e confirme. O navegador verifica a assinatura da loja e o ID do pacote, descarta o arquivo compactado e mantém os arquivos de execução até a remoção. A compatibilidade depende das APIs disponíveis no WebView2.

Em **Menu → Extensões**, é possível importar arquivos locais CRX, NEX ou ZIP compatíveis com Manifest V3. Importe apenas de fontes confiáveis. A importação manual não autentica o editor.

## Atalhos

- **Ctrl+L** seleciona o endereço.
- **Ctrl+Shift+T** recupera uma aba fechada.
- **Ctrl+Shift+N** abre uma janela privada.
- **Ctrl+J** abre os downloads.
- **F8** abre o registro de diagnóstico.

[Código-fonte da edição estável](https://github.com/UserMsOficial/Alysson-s-bowser/tree/fonte/estavel/native)
