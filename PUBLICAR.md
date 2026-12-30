# Distribuição do Aether Browser

1. No ramo fonte/estavel, altere native/release.json. Use a versão visível Beta 1.0, aumente build e resuma as mudanças em notes. Rode os testes e envie o código.
2. Em main, execute o fluxo assinar.yml pelo GitHub Actions. Ele compila o ramo de fontes, assina o manifesto com o segredo AETHER_KEY já configurado, testa no Windows x64 e ARM64 em pasta descartável e promove a versão no GitHub Releases. Não publique a chave privada.
3. Confira o manifesto, a assinatura e os arquivos no canal latest usando native/verify_release.cjs. Os nomes antigos ainda atendem aos clientes anteriores. A impressão digital da chave pública está fixada no verificador.
4. O instalador público fica em https://github.com/UserMsOficial/Alysson-s-bowser/releases/latest/download/Aether_Setup.exe. O fluxo publicar.yml destina-se somente a pacotes já assinados no diretório dist.

A assinatura do manifesto e a certificação Authenticode do Windows são independentes.
