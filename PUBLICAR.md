# Publicação do Aether Browser

1. No ramo fonte/estavel, aumente build em native/release.json, mantenha Beta 1.0 e atualize as notas nos dois idiomas e os recursos de versão.
2. Salve o SHA completo do commit aprovado de fonte/estavel em .github/release-source no ramo main. Use [publicar] na mensagem do commit ou acione assinar.yml manualmente. A automação compila, executa os testes de interface, assina o manifesto, testa Windows x64 e ARM64 e confere os pacotes baixados.
3. A versão pública inclui somente Aether_Setup.exe e Aether_Setup_ARM64.exe. O ramo canal contém canal.json, update.json e update.sig. Nunca edite o manifesto assinado manualmente.
4. Confira a assinatura e o conteúdo extraído dos dois instaladores com native/verify_release.cjs. A assinatura do manifesto não fornece certificação Authenticode.

O primeiro acesso a partir da compilação 10107 ou anterior requer fechar o navegador e executar o instalador da nova versão no mesmo diretório. A partir de 10108 o aplicativo verifica o instalador, extrai a carga em pasta temporária e verifica o executável antes da troca.

## Após a build 10112

Em Settings → Environments, crie assinatura, selecione Required reviewers e limite a implantação a main. Com uma cópia segura da chave atual, salve-a somente como segredo de ambiente AETHER_RELEASE_KEY. Confira a chave pública antes de remover as cópias antigas dos segredos do repositório. Não crie outra chave para essa mudança. Não envie a chave por mensagem, arquivo do repositório ou issue.

Revise o commit de fonte/estavel resolvido em preparar antes de aprovar a assinatura. A automação deve parar sem revisores ou chave. Para assinar os executáveis com Authenticode, ainda é preciso um certificado ou serviço de assinatura separado.
