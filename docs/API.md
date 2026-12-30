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
2. Adicione validação de tipo, intervalo, origem e tamanho ao receptor em main.cpp. Mantenha operações de disco ou rede fora do caminho de pintura.
3. Encaminhe o resultado ao controle correto. Se a aba fechar antes da resposta, descarte o resultado sem deixar recursos abertos.
4. Teste sucesso, entrada inválida, modo privado e fechamento durante a operação. Atualize este contrato e as notas.

## Limites de confiança da build 10111

- A interface usa a origem interna e o documento principal verificados no recebimento e na execução. WM_APP só sinaliza tarefas na fila local do processo.
- security.hpp exige a mesma origem HTTPS e uma aba ativa para pedir permissões sensíveis. A resposta vale para um pedido. Permissões antigas devem ser removidas nas configurações. O modo isolado proíbe navegações HTTP e usa um perfil InPrivate com extensões desativadas.
- O salvamento usa DPAPI no escopo da conta atual. downloads.json, background.json e extensions.json passam pela mesma proteção na migração. Erros de leitura preservam o arquivo. Não mova esses arquivos entre contas. Cookies, senhas e cache continuam sob controle do WebView2.
- O filtro recordable omite formatos conhecidos de links com tokens no histórico, nas sugestões e na restauração. Não reconhece todo segredo possível. O navegador ainda precisa enviar o link original ao site de destino. Favoritos antigos e arquivos baixados são preservados.
- Novas instalações e atualizações que solicitam debugger, proxy, management ou nativeMessaging são recusadas. Extensões já instaladas podem continuar lendo páginas autorizadas no perfil comum. A assinatura da loja não garante privacidade.
- Execute node native/test_111.cjs após o empacotamento. O Windows valida as configurações reais do WebView2, a migração DPAPI e a recuperação de registros em pastas descartáveis. Autenticação do Google e transações bancárias reais não fazem parte da suíte.
