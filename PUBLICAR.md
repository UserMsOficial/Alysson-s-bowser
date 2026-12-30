# Publicação do Aether Browser

1. No ramo fonte/estavel, aumente build em native/release.json, mantenha Beta 1.0 e atualize as notas nos dois idiomas e os recursos de versão.
2. Acione assinar.yml no ramo main. A automação compila, usa a chave AETHER_KEY configurada nos segredos, testa Windows x64 e ARM64 e confere os pacotes baixados.
3. A versão pública inclui somente Aether_Setup.exe e Aether_Setup_ARM64.exe. O ramo canal contém canal.json, update.json e update.sig. Nunca edite o manifesto assinado manualmente.
4. Confira a assinatura e o conteúdo extraído dos dois instaladores com native/verify_release.cjs. A assinatura do manifesto não fornece certificação Authenticode.

O primeiro acesso a partir da compilação 10107 ou anterior requer fechar o navegador e executar o instalador da nova versão no mesmo diretório. A partir de 10108 o aplicativo verifica o instalador, extrai a carga em pasta temporária e verifica o executável antes da troca.
