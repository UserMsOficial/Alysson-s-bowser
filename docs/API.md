# API interna do Aether Browser · Beta 1.0

## Limite de confiança

O recurso 101 contém a interface empacotada por native/pack.cjs. Somente o controle da interface em https://aether.invalid/index.html deve enviar comandos ao host. As páginas visitadas ficam em outros controles, sem acesso à ponte. Não exponha a ponte a extensões ou a iframes. Esta API é privada e acompanha a compilação do executável.

## Contrato

O JavaScript usa post para montar um objeto com cmd. O despachante command em native/main.cpp recebe a mensagem e o host envia objetos identificados por event. A entrega é assíncrona. Exemplo de chamada interna para abrir um endereço com a identidade Trabalho em uma aba existente:

```js
post('go', {id: tab.id, url: 'https://example.org/', space: 2})
```

| Comando ou evento | Responsabilidade | Invariante |
|---|---|---|
| go | Abrir uma URL com id e space | Validar o destino no host. Não reutilizar um controle de outro perfil. |
| layout | Atualizar posição e visibilidade dos controles | Recalcular ao mudar a escala ou abrir painéis. |
| settings e save | Aplicar preferências e persistir o estado | Nunca gravar a sessão privada na restauração. |
| news | Carregar manchetes pelo host | Fontes fixas em news.hpp. Exibir títulos como texto e validar links. |
| builtin | Instalar item do catálogo de catalog.hpp | Usar somente identificadores conhecidos. Exigir confirmação. |
| windows | Encaminhar ações da barra de tarefas | Tratar somente ações conhecidas. |
| update | Solicitar atualização | Conferir assinatura, arquitetura, número interno e hash antes da troca. |

Verifique os campos exatos no emissor e no receptor antes de alterar um contrato. Não use títulos de páginas como identificadores. Ao retornar de uma operação COM, confira a existência da aba e o estado de fechamento antes de alterar a interface. Finalize deferrals também nos caminhos de erro.

## Identidades e duração dos dados

Os espaços 0 a 3 representam padrão, pessoal, trabalho e secundário. Usam perfis do WebView2 com cookies e armazenamento separados. As regras por hostname se aplicam à navegação iniciada pela interface. Não são um firewall para redirecionamentos. Favoritos, histórico comum e lista de downloads são do aplicativo.

O espaço 4 cria um ambiente WebView2 com diretório próprio e sessão InPrivate. Pop-ups associados precisam manter o ambiente de origem. Não restaure essa URL numa aba comum. O processo host continua compartilhado. O isolamento adicional consome memória e não substitui a sandbox do sistema.

## Extensão da API

1. Inclua o emissor e a tradução em native/experience.js ou no módulo responsável pela tela.
2. Adicione validação de tipo, intervalo, origem e tamanho ao receptor em commands.inc. Mantenha operações de disco ou rede fora do caminho de pintura.
3. Encaminhe o resultado ao controle correto. Se a aba fechar antes da resposta, descarte o resultado sem deixar recursos abertos.
4. Teste sucesso, entrada inválida, modo privado e fechamento durante a operação. Atualize este contrato e as notas.

## Limites de confiança da build 10112

- A interface usa a origem interna e o documento principal verificados no recebimento e na execução. WM_APP só sinaliza tarefas na fila local do processo.
- security.hpp exige a mesma origem HTTPS e uma aba ativa para pedir permissões sensíveis. A resposta vale para um pedido. Permissões antigas devem ser removidas nas configurações. O modo isolado proíbe navegações HTTP e usa um perfil InPrivate com extensões desativadas.
- O salvamento usa DPAPI no escopo da conta atual. downloads.json, background.json e extensions.json passam pela mesma proteção na migração. Erros de leitura preservam o arquivo. Não mova esses arquivos entre contas. Cookies, senhas e cache continuam sob controle do WebView2.
- O filtro recordable omite formatos conhecidos de links com tokens no histórico, nas sugestões e na restauração. Não reconhece todo segredo possível. O navegador ainda precisa enviar o link original ao site de destino. Favoritos antigos e arquivos baixados são preservados.
- Novas instalações e atualizações que solicitam debugger, proxy, management ou nativeMessaging são recusadas. Extensões já instaladas podem continuar lendo páginas autorizadas no perfil comum. A assinatura da loja não garante privacidade.
- Execute node native/test_111.cjs após o empacotamento. O Windows valida as configurações reais do WebView2, a migração DPAPI e a recuperação de registros em pastas descartáveis. Autenticação do Google e transações bancárias reais não fazem parte da suíte.

## Comandos da Beta 1.0

- `clear` recebe `kind` (sites, passwords, cache ou permissions) e `scope` (-1 todas, 0 padrão, 1 pessoal, 2 trabalho, 3 secundária, 4 isoladas abertas, 5 ChatGPT). A janela privada opera dentro da própria sessão. A confirmação nativa mostra o escopo. O lote aguarda cada retorno do WebView2, informa falhas parciais e bloqueia a saída durante a limpeza.
- `exportStars`, `importPasswords` e `showPassword` usam diálogos nativos. A interface e os sites não recebem o CSV nem as senhas. O cofre local usa DPAPI. A consulta exige a identidade padrão e a origem HTTPS correspondente.
- `later` adia a oferta por 24 horas. A identificação da build e o prazo ficam em later.txt. Janelas privadas e de recuperação validam o aviso assinado em disco. A manutenção confere o instalador e o executável extraído para a arquitetura local.
- O painel usa Assistant nos redirecionamentos e pop-ups dos provedores permitidos. Alguns provedores recusam navegadores incorporados. Um teste de roteamento não confirma a autenticação real.

## Organização e testes

main.cpp coordena a inicialização. Os módulos .inc ainda compartilham a unidade de compilação e o estado do processo. tabs.inc trata eventos, controllers.inc cria WebViews, extensions.inc gerencia extensões e downloads.hpp trata transferências. identities.hpp organiza perfis e limpeza. messages.cpp contém traduções nativas. Aplique clang-format aos arquivos C++ alterados com a configuração da raiz. Mantenha a ordem dos includes.

Após empacotar, use bash native/test-ui.sh com Playwright e CHROME definidos. test_windows.cpp executa testes com dados descartáveis no Windows. test_identity.hpp cobre seleção e limpeza, roteamento do painel, falhas de atualização, adiamento e verificação de pacotes. O teste de elevação usa uma função de obtenção simulada. A confirmação do UAC precisa ser testada em uma instalação protegida.
