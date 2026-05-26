# Currículo Online — Angelo Prebianca (DS881 / GRR20240734)

Currículo profissional desenvolvido como aplicação **Clay (C) compilada para WebAssembly**, renderizada diretamente no DOM via o renderer HTML oficial do Clay. Sem Node.js, sem Emscripten — apenas `clang --target=wasm32 -nostdlib` + `wasm-ld`.

**Link em produção:** [https://angelopre.github.io/ds881-curriculo-GRR20240734/](https://angelopre.github.io/ds881-curriculo-GRR20240734/)

---

## Stack / Arquitetura

| Camada | Tecnologia |
| :--- | :--- |
| UI / Layout | [Clay](https://github.com/nicbarker/clay) — biblioteca de layout imediato em C |
| Compilação | `clang --target=wasm32 -nostdlib` + `wasm-ld` (pacote `lld`) |
| Runtime web | `clay-html-renderer.html` (renderer oficial do Clay, vendorizado em `web/`) |
| Hospedagem | GitHub Pages (subpath `/ds881-curriculo-GRR20240734/`) |
| CI/CD | GitHub Actions — build WASM + deploy automático na `main` |
| Dev local | Docker (`docker compose up`) → `http://localhost:8080` |

O binário `.wasm` é gerado pelo `build.sh` com as flags:

```sh
clang -Os -DCLAY_WASM -mbulk-memory --target=wasm32 -nostdlib \
  -Wl,--strip-all -Wl,--export-dynamic -Wl,--no-entry \
  -Wl,--export=__heap_base -Wl,--initial-memory=6553600 \
  -o dist/index.wasm src/main.c
```

Nenhuma dependência de Node.js ou Emscripten é necessária.

---

## Como rodar localmente com Docker

> Pré-requisito: Docker e Docker Compose instalados.

```sh
docker compose up --build
```

Após a build, abra **http://localhost:8080** no navegador.

O container compila o WASM em uma etapa multi-stage e serve os arquivos estáticos da pasta `dist/` na porta 8080 via um servidor HTTP minimalista (imagem final ~3 MB).

### Desenvolvimento com hot-reload

```sh
docker compose --profile dev up dev
```

Sobe um container de desenvolvimento que faz **bind-mount** do código-fonte e **recompila o WASM automaticamente** ao salvar arquivos em `src/`, `web/` ou `assets/` (via `inotify`), servindo em **http://localhost:8080**. Após salvar, basta atualizar o navegador.

### Alternativa: build direta (requer clang + lld)

```sh
# Ubuntu/Debian
sudo apt-get install -y clang lld

chmod +x build.sh && ./build.sh
# Saída gerada em dist/

# WASM não roda via file:// — sirva a pasta dist por HTTP:
cd dist && python3 -m http.server 8080
# depois abra http://localhost:8080
```

---

## Estrutura de Pastas

```
.
├── src/
│   ├── main.c              # Aplicação Clay (lógica de layout e conteúdo)
│   └── clay.h              # Biblioteca Clay vendorizada (não ignorada pelo git)
├── web/
│   ├── index.html          # Shell de entrada (renderer HTML do Clay embutido) + boot do wasm
│   └── assets/
│       └── bg.webp         # Fundo (paisagem) otimizado: 12 MB → ~36 KB
├── assets/
│   └── eu.png              # Foto de perfil (otimizada)
├── build.sh                # Script de build: compila main.c → dist/
├── Dockerfile              # Multi-stage: builder (clang) + servidor estático
├── docker-compose.yml      # Sobe o container na porta 8080
├── .dockerignore           # Exclui .git, .planning, dist/, etc. do contexto
├── .github/
│   └── workflows/
│       └── deploy.yml      # Pipeline CI/CD (lint → build WASM → deploy Pages)
└── dist/                   # Gerado pelo build.sh (ignorado pelo git)
    ├── index.html          # = web/index.html
    ├── index.wasm          # binário WASM compilado
    └── assets/             # eu.png + bg.webp
```

---

## CI/CD — Pipeline GitHub Actions

O workflow em `.github/workflows/deploy.yml` executa automaticamente a cada push:

| Etapa | Trigger | Descrição |
| :--- | :--- | :--- |
| `lint` | push + PR | Verifica sintaxe do código C (`clang --analyze` ou similar) |
| `build` | push + PR | Instala `clang lld` → executa `./build.sh` → empacota `dist/` como Pages artifact |
| `deploy` | push na `main` apenas | Publica o artifact no GitHub Pages via `actions/deploy-pages@v4` |

PRs apenas executam `lint` + `build` (validação). O deploy só ocorre após merge na `main`.

---

## Governança — Branch Protection e Fluxo de Trabalho

### Proteção da branch `main`

A branch `main` está configurada como **protegida** no GitHub com as seguintes regras:

- Push direto na `main` é **proibido**.
- Toda alteração deve ser feita em uma branch secundária (ex: `feat/nome-da-feature`) e integrada via **Pull Request**.
- O merge só é permitido se o pipeline de CI estiver com status verde (jobs `lint` e `build` passando).
- Histórico linear preservado.

<img width="991" height="853" alt="image" src="https://github.com/user-attachments/assets/9fe8beea-fa83-4946-9849-b2b64bec9758" />
<img width="1055" height="883" alt="image" src="https://github.com/user-attachments/assets/81c938d8-b564-427b-8fff-b4715376c73a" />


### Fluxo de trabalho

```
feature-branch → Pull Request → CI verde → Merge na main → Deploy automático
```

### Mensagens de commit

Seguem o padrão [Conventional Commits](https://www.conventionalcommits.org/):

```
feat: adiciona seção de idiomas ao currículo
fix: corrige alinhamento da sidebar no mobile
ci: adiciona job de lint ao workflow
docs: atualiza README com instruções de build
```

---

## Créditos

- Layout engine: [Clay](https://github.com/nicbarker/clay) por Nic Barker (nicbarker/clay) — licença MIT.
- Disciplina: DS881 — UFPR.
