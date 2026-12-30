# Aether Browser Beta 1.0

Aplicativo Win32 em C++20 com WebView2. A interface local usa HTML, CSS e JavaScript embutidos em um recurso do executável. Não há dependência de Python. A interface recebe comandos somente do controle interno, que usa uma rota interna reservada. As páginas da web usam controles separados com mensagens desativadas. O painel do ChatGPT possui perfil separado e é criado sob demanda.

## Reproduzir a compilação em Linux

Use MinGW-w64 x86_64 com GCC 14 ou posterior, binutils, Node.js para empacotar o recurso, nlohmann/json 3.11, NSIS 3.11, curl e unzip. No Debian os pacotes incluem g++-mingw-w64-x86-64-posix, binutils-mingw-w64-x86-64, gcc-mingw-w64-x86-64-posix, nlohmann-json3-dev, nsis e nsis-common. Na pasta pai de native, rode bash native/compilar.sh. O script baixa o SDK do NuGet e o bootstrapper Evergreen da Microsoft. Confirme a origem e a assinatura dos binários antes de distribuir. Os artefatos saem em build. Para reprodução exata use a mesma versão do bootstrapper, compilador e bibliotecas. A versão do bootstrapper baixada pode mudar.

## Verificações

O script teste.cjs usa Playwright com Chromium e um substituto local para a comunicação do WebView2. Execute na pasta pai após compilar, com Chromium instalado e a variável CHROME apontando para seu executável. Os testes da interface não substituem o teste dos componentes nativos.

Em Windows x64, teste o instalador com e sem o runtime, a pasta escolhida, o atalho e a desinstalação. Verifique navegação em HTTPS, abertura e fechamento de abas, histórico após reiniciar, privacidade de uma janela separada, suspensão, downloads e a importação com uma cópia de dados de teste. Confirme que o painel não inicia quando o botão está oculto. O aplicativo usa %LOCALAPPDATA%\AetherBrowser. Leia Guia.txt para detalhes e limitações.

## Diagnóstico da abertura

A tela principal é atendida em memória pelo WebResourceRequested do controle de interface, no endereço reservado https://aether.invalid/index.html. O conteúdo vem do recurso 101 e não exige um servidor externo. O host recebe confirmações separadas do JavaScript e da montagem visual. Um temporizador nativo de 15 segundos funciona mesmo sem a interface web. O parâmetro --recovery usa controles Win32, diretório WebView2 separado e modo privado, sem carregar a interface HTML.

Para simular a comunicação do host, execute node native/diagnostico.cjs com CHROME apontando para Chromium e Playwright disponível. A suíte cobre os cenários normal, privado, restauração, sessão malformada e mensagem de inicialização ausente. Verifique também em Windows a abertura de logs.txt com F8 e o atalho de recuperação. O teste de Chromium não executa os callbacks COM.

O script baixa EasyList, EasyList Portuguese e EasyPrivacy antes de chamar pack.cjs. O empacotamento gera no diretório build os dados de filtros e o SHA-256 dos recursos. Os números de filtros podem variar com a publicação das listas. A verificação interna detecta corrupção acidental. A autenticidade da atualização depende do manifesto assinado.
Para testes da interface, a partir da raiz execute node native/test_release.cjs e node native/test_beta.cjs com Playwright disponível e CHROME apontando para o Chromium. O segundo usa dados simulados para a previsão e para uma oferta futura de atualização. O validador de Windows usa o WebView2 e perfis descartáveis para cookies, extensão, transferências, DPAPI e substituição do aplicativo.

## Windows ARM64

Após bash native/compilar.sh, execute bash native/arm.sh na raiz do projeto. O segundo passo reutiliza os recursos e o SDK, seleciona WebView2Loader.dll ARM64 e usa LLVM-MinGW com a verificação de integridade de native/arm-toolchain.sh. Requer tar e xz. Confira com file build/Aether_ARM64.exe. O instalador NSIS é um bootstrapper x86 que instala o aplicativo ARM64 nativo. Teste em Windows on Arm antes de distribuir.

## Shield e instalador

O empacotamento também inclui EasyList Portuguese. Os arquivos de dados usam LF e têm o aviso de licença em LICENSES.txt. O índice é construído no navegador. Execute build/filters na raiz e node native/test_110.cjs após gerar os recursos. O teste de YouTube usa HTML de teste local, sem anúncios reais ou credenciais. O instalador inclui um assistente Win32 x86 compilado com o LLVM-MinGW verificado de native/arm-toolchain.sh, inclusive na distribuição x64. O executável do navegador permanece nativo da plataforma escolhida.
