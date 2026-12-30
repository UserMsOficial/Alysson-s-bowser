# Aether Browser • Beta 1.0

Navegador para Windows x64, em C++20 e Microsoft Edge WebView2.

**[Instalador para Windows x64](https://github.com/UserMsOficial/Alysson-s-bowser/releases/latest/download/Aether_Setup.exe)** · [Notas de lançamento](https://github.com/UserMsOficial/Alysson-s-bowser/releases) · [Código-fonte](https://github.com/UserMsOficial/Alysson-s-bowser/tree/fonte/estavel/native)

## Atualizar

Quem já usa o canal atual desde a compilação 10103 pode abrir **Menu → Sobre e atualizações → Verificar agora → Atualizar e reiniciar**. Feche janelas privadas e conclua os downloads ativos primeiro. As versões com a chave anterior precisam do novo instalador uma vez. O endereço do repositório, os nomes de compatibilidade no GitHub e o diretório do perfil são mantidos para preservar a migração. Em instalações atualizadas pelo aplicativo, o executável pode conservar o nome anterior.

## Primeiros passos

- Clique com o botão direito em uma aba para fixar, duplicar ou agrupar. Use Ctrl+1 a 9 para alternar e ◫ para abrir dois sites lado a lado.
- Em Configurações, personalize a página inicial, monitore processos, escolha o navegador padrão no Windows e configure as exceções do Aether Shield.
- Em Downloads, use Adicionar link para transferências públicas compatíveis com o BITS. A retomada dos downloads de sites autenticados depende do WebView2 na mesma sessão.
- Em Extensões, revise as permissões antes da instalação. A compatibilidade com Manifest V3 depende das APIs disponíveis no WebView2.
- Pressione F8 para consultar o diagnóstico local.

## Distribuição

A atualização valida uma assinatura do manifesto e o SHA-256 do aplicativo. A instalação usa o perfil do usuário. Não há certificado Authenticode nesta edição. Mantenha as proteções do Windows ativadas. Consulte as notas e os arquivos atuais em Releases.

## Ajustes da Beta 1.0 • compilação 10106

A janela principal verifica o canal ao iniciar e depois a cada seis horas. Se uma compilação posterior for autenticada, use Atualizar e reiniciar para continuar. A versão anterior ainda usa o fluxo anterior para receber a 10106.

Use Ctrl+Shift+A para pesquisar abas e o campo de Configurações para localizar recursos. Os favoritos de Chrome, Edge e Firefox são importados a partir de um arquivo HTML exportado pelo navegador de origem. Os ícones das sugestões são armazenados localmente após visitar os sites.

O Aether Shield inclui um subconjunto das regras de domínio da EasyList e da EasyPrivacy. Consulte native/LICENSES.txt para atribuição e native/Guia.txt para opções de privacidade e limites do runtime. Em computadores sem acesso ao WebView2 Evergreen, a instalação exige o suporte da administração de TI.
