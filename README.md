# Aether Browser · Beta 1.0

Navegador em C++20 para Windows com WebView2 Evergreen, controle de identidades por aba e filtros de rastreamento locais.

[Instalar em Windows x64](https://github.com/UserMsOficial/Alysson-s-bowser/releases/latest/download/Aether_Setup.exe) · [Instalar em Windows ARM64](https://github.com/UserMsOficial/Alysson-s-bowser/releases/latest/download/Aether_Setup_ARM64.exe) · [Versões](https://github.com/UserMsOficial/Alysson-s-bowser/releases)

## Instalação

Escolha o instalador da arquitetura do Windows. A instalação é feita para a conta atual. O assistente acompanha o Windows em português ou inglês e permite alterar o idioma. O idioma alternativo é inglês. O navegador instalado se chama Aether.exe nas duas plataformas.

Ao atualizar uma instalação antiga, o aplicativo pode executar uma vez o instalador verificado para corrigir a associação HTTP/HTTPS e os atalhos. O perfil antigo permanece em seu local de origem para preservar sessões e caminhos das extensões. Se a migração automática falhar, feche as janelas e use o instalador oficial no diretório registrado.

As atualizações verificam assinatura do manifesto e SHA-256 por arquitetura. Esta versão ainda não tem certificado Authenticode. Mantenha as proteções do Windows ativas.

## Uso

- Em Configurações, escolha Idioma, Aparência ou Identidades por site.
- Clique no botão de pessoa junto ao endereço e escolha uma identidade. Cada perfil separa cookies e sessões. Favoritos, histórico comum e transferências pertencem ao aplicativo. A aba isolada usa uma instância adicional e consome mais memória.
- Abra Notícias e novidades para consultar a BBC e as notas da versão. A linha do tempo é local e usa o histórico de navegação.
- A galeria em Extensões inclui dois complementos locais opcionais. Revise as permissões antes de instalar qualquer pacote.
- Use Ctrl+Shift+A para encontrar abas e F8 para abrir o diagnóstico.

## Desenvolvimento

[Fontes](https://github.com/UserMsOficial/Alysson-s-bowser/tree/fonte/estavel) · [API interna](https://github.com/UserMsOficial/Alysson-s-bowser/blob/fonte/estavel/docs/API.md) · [Guia de contribuição](https://github.com/UserMsOficial/Alysson-s-bowser/blob/fonte/estavel/CONTRIBUTING.md)
