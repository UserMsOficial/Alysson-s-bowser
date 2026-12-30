# Contribuir para o Aether Browser

Use fonte/estavel como base das alterações no produto. O ramo main contém a automação de distribuição. Abra uma alteração por assunto e descreva o problema, a reprodução, o comportamento esperado e as arquiteturas verificadas. Inclua capturas sem dados pessoais para mudanças visuais.

## Ambiente e testes

Siga [a compilação](native/COMPILAR.md). Para testar a interface, instale Playwright em um ambiente de desenvolvimento e defina CHROME como caminho absoluto para Chromium. Na raiz, depois de empacotar, execute:

```bash
set -e
for suite in test_release test_beta test_107 test_108 diagnostico teste; do
  node "native/$suite.cjs"
done
```

As simulações testam a interface, sem substituir o WebView2. Consulte [a API](docs/API.md) antes de mudar mensagens ou o ciclo de vida das abas. Não edite packed.html diretamente. Mantenha as duas traduções, foco por teclado e contraste nos temas claro e escuro.

## Revisão no Windows

- Em uma conta de teste, verifique instalação limpa, atualização no mesmo caminho e desinstalação. Confira o nome em Aplicativos Padrão, atalhos e abertura de HTTPS sem alterar a escolha do usuário.
- Faça login com duas contas no mesmo site, teste pop-ups, feche uma aba isolada e reinicie. Confira a separação de cookies e a ausência da URL isolada na sessão restaurada.
- Teste cancelar uma extensão local, tentar instalá-la duas vezes e remover um item do catálogo. Confira a tela de notícias offline e em janela privada.
- Execute a suíte nativa em perfil descartável. Informe versão do Windows, arquitetura, versão do WebView2 e o que não foi testado.

Nunca anexe perfis, chaves, cookies, URLs particulares ou logs sem revisão. Relate falhas sensíveis de forma privada ao mantenedor. Para distribuir, siga [PUBLICAR.md](PUBLICAR.md).
