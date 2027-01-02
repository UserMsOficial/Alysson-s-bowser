# Aether Browser · Beta 1.0

Navegador em C++20 para Windows com WebView2 Evergreen, controle de identidades por aba e filtros de rastreamento locais.

[Instalar em Windows x64](https://github.com/UserMsOficial/Alysson-s-bowser/releases/latest/download/Aether_Setup.exe) · [Instalar em Windows ARM64](https://github.com/UserMsOficial/Alysson-s-bowser/releases/latest/download/Aether_Setup_ARM64.exe) · [Versões](https://github.com/UserMsOficial/Alysson-s-bowser/releases)

## Instalação

Escolha o instalador da arquitetura do Windows. A instalação é feita para a conta atual. O assistente acompanha o Windows em português ou inglês e permite alterar o idioma. O idioma alternativo é inglês. O navegador instalado se chama Aether.exe nas duas plataformas.

Se você usa a compilação 10107 ou anterior, feche o navegador e execute o instalador uma vez na mesma pasta, preservando seu perfil. A partir de 10108 a atualização interna usa o ramo canal para metadados assinados e verifica tanto o instalador quanto o aplicativo extraído.

As atualizações verificam assinatura do manifesto e SHA-256 por arquitetura. Esta versão ainda não tem certificado Authenticode. Mantenha as proteções do Windows ativas.

## Beta 1.0 · Build 10114

- Abas inativas podem liberar memória após 30 minutos. Ao reabrir, formulários não enviados podem se perder. Ajuste em Desempenho.
- O painel mede a RAM privada dos processos. A opção de preparar a próxima aba começa desligada.
- Em Configurações, salve favoritos e histórico em um arquivo .aether protegido por senha. A restauração mescla os dados. Senhas de sites e cookies ficam no computador.
- O Shield reconhece subdomínios do mesmo site. Ao desligar o Shield, a interceptação de requisições para.
- Saíram o clima, o papel de parede, o painel ChatGPT, a barra de serviços, a galeria local, a importação do antigo Ryuu, os limites de rede, as transferências BITS e a meta de RAM.

## Uso

- Em Configurações, escolha Idioma, Aparência ou Identidades por site.
- Clique no avatar e selecione Identidades desta aba. Cada perfil separa cookies e sessões. Favoritos, histórico comum e transferências pertencem à conta local. A aba isolada usa uma instância adicional e consome mais memória.
- Abra Notícias e novidades para consultar a BBC e as notas da versão. A consulta só ocorre ao abrir a aba. A atividade recente fica em Histórico.
- Revise as permissões antes de instalar qualquer pacote.
- Use Ctrl+Shift+A para encontrar abas e comandos e F8 para abrir o diagnóstico.

## Desenvolvimento

[Fontes](https://github.com/UserMsOficial/Alysson-s-bowser/tree/fonte/estavel) · [API interna](https://github.com/UserMsOficial/Alysson-s-bowser/blob/fonte/estavel/docs/API.md) · [Guia de contribuição](https://github.com/UserMsOficial/Alysson-s-bowser/blob/fonte/estavel/CONTRIBUTING.md)

## Aether Accounts · Beta 1.0 · 10113

Clique no avatar para criar contas locais. Personalize o nome, a foto e a cor. A conta Principal conserva os dados existentes. Trocar de conta reinicia o navegador. O modo Visitante usa uma sessão privada independente.

A senha é opcional e não tem recuperação online. Ela controla o acesso pelo navegador. Em um computador compartilhado, use contas distintas do Windows. Consulte native/Guia.txt.
