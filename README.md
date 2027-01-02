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
- Clique no botão de pessoa junto ao endereço e escolha uma identidade. Cada perfil separa cookies e sessões. Favoritos, histórico comum e transferências pertencem ao aplicativo. A aba isolada usa uma instância adicional e consome mais memória.
- Abra Notícias e novidades para consultar a BBC e as notas da versão. A consulta só ocorre ao abrir a aba. A atividade recente fica em Histórico.
- Revise as permissões antes de instalar qualquer pacote.
- Use Ctrl+Shift+A para encontrar abas e comandos e F8 para abrir o diagnóstico.

## Desenvolvimento

[Fontes](https://github.com/UserMsOficial/Alysson-s-bowser/tree/fonte/estavel) · [API interna](https://github.com/UserMsOficial/Alysson-s-bowser/blob/fonte/estavel/docs/API.md) · [Guia de contribuição](https://github.com/UserMsOficial/Alysson-s-bowser/blob/fonte/estavel/CONTRIBUTING.md)

## Aether Accounts · A partir da build 10113

- Clique no avatar e escolha **Criar conta local**. Não precisa de e-mail.
- A conta Principal mantém os dados antigos. As novas contas começam vazias.
- Cada conta separa favoritos, histórico, sessões, senhas e extensões. A troca reinicia o Aether.
- Se definir uma senha, guarde-a. O navegador não oferece recuperação online. Para compartilhar o computador com outras pessoas, use contas do Windows separadas.
- Em **Identidades desta aba**, você ainda pode separar sessões dentro da mesma conta. **Visitante** abre uma sessão privada sem carregar o perfil.

Confira o número da build na [última publicação](https://github.com/UserMsOficial/Alysson-s-bowser/releases/latest) antes de instalar.

## Beta 1.0 · Build 10112

- Limpe uma identidade ou todas, incluindo o painel ChatGPT.
- Adie uma atualização por 24 horas.
- Exporte favoritos em HTML e importe senhas de sites HTTPS em CSV.
- Na identidade padrão, use o ícone de chave para consultar a senha. Apague o CSV quando terminar.

Instalações antigas em pastas protegidas podem precisar do instalador uma vez para substituir o auxiliar de atualização.

[Privacidade](PRIVACY.md) · [Direitos reservados](LICENSE)

### Publicação

O fluxo exige aprovação no ambiente `assinatura` e usa o segredo `AETHER_RELEASE_KEY`. A publicação para antes da assinatura se a configuração estiver incompleta. O arquivo `.github/release-source` identifica o commit selecionado. [Guia de publicação](https://github.com/UserMsOficial/Alysson-s-bowser/blob/fonte/estavel/PUBLICAR.md)
