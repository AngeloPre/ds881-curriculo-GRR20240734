// ---------------------------------------------------------------------------
// Currículo / Portfólio de Angelo Prebianca — UI em Clay (C) compilada para WASM.
// Layout declarativo fiel ao index.html/style.css de referência. Renderizado para
// o DOM pelo clay-html-renderer (ver web/index.html). Build: clang --target=wasm32.
// ---------------------------------------------------------------------------
#define CLAY_IMPLEMENTATION
#include "clay.h"

// --- Estado global ---------------------------------------------------------
double windowWidth = 1024, windowHeight = 768;
int activeTab = 0; // 0 = Work, 1 = Education, 2 = Other Interests
uint32_t ACTIVE_RENDERER_INDEX = 0; // lido pelo bootstrap JS: 0 = renderer HTML

// IDs de fonte (família = Nunito; o peso é resolvido por fontId no renderer)
const uint32_t FONT_BODY    = 0; // 400
const uint32_t FONT_HEAVY   = 1; // 800 (nome, títulos de seção, abas)
const uint32_t FONT_ROLE    = 2; // 700 (cargo)
const uint32_t FONT_COMPANY = 3; // 600 (empresa/escola)

// --- Paleta (derivada de style.css) ---------------------------------------
const Clay_Color C_SIDEBAR    = (Clay_Color){ 72,  12, 157, 255 }; // hsl(265,86%,33%)
const Clay_Color C_SIDEBAR_TOP= (Clay_Color){ 48,   9, 110, 255 }; // banda superior
const Clay_Color C_WHITE      = (Clay_Color){ 255, 255, 255, 255 };
const Clay_Color C_FADED      = (Clay_Color){ 223, 223, 235, 255 };
const Clay_Color C_STAR_FULL  = (Clay_Color){ 255, 255, 255, 255 };
const Clay_Color C_STAR_HALF  = (Clay_Color){ 255, 255, 255,  95 };
const Clay_Color C_STAR_EMPTY = (Clay_Color){ 255, 255, 255,  60 };
const Clay_Color C_TEXT       = (Clay_Color){ 37,  52,  57, 255 }; // #253439
const Clay_Color C_MUTED      = (Clay_Color){ 90, 100, 110, 255 };
const Clay_Color C_NAV_ON     = (Clay_Color){ 16,  31,  36, 255 };
const Clay_Color C_NAV_OFF    = (Clay_Color){ 16,  31,  36, 120 };
const Clay_Color C_ACCENT     = (Clay_Color){ 95,  35, 180, 255 };
const Clay_Color C_DIVIDER    = (Clay_Color){ 16,  31,  36,  40 };
const Clay_Color C_TRANSPARENT= (Clay_Color){ 0, 0, 0, 0 };

// --- Arena por frame (URLs de imagem e dados de link) ----------------------
typedef struct { void *memory; uintptr_t offset; } Arena;
Arena frameArena = {0};

Clay_String *FrameAllocateString(Clay_String string) {
    Clay_String *allocated = (Clay_String *)((char *)frameArena.memory + frameArena.offset);
    *allocated = string;
    frameArena.offset += sizeof(Clay_String);
    return allocated;
}

typedef struct { Clay_String link; bool cursorPointer; bool disablePointerEvents; } LinkData;
LinkData *FrameAllocateLink(LinkData data) {
    LinkData *allocated = (LinkData *)((char *)frameArena.memory + frameArena.offset);
    *allocated = data;
    frameArena.offset += sizeof(LinkData);
    return allocated;
}

// --- Interação: clique nas abas -------------------------------------------
void HandleTabClick(Clay_ElementId elementId, Clay_PointerData pointer, void *userData) {
    (void)elementId;
    if (pointer.state == CLAY_POINTER_DATA_PRESSED_THIS_FRAME) {
        activeTab = (int)(intptr_t)userData;
    }
}

// --- Componentes reutilizáveis --------------------------------------------

// Uma estrela individual (cheia / meia / vazia) representada por glifo unicode.
static void Star(int kind) { // 0 vazia, 1 meia, 2 cheia
    Clay_Color color = kind == 2 ? C_STAR_FULL : (kind == 1 ? C_STAR_HALF : C_STAR_EMPTY);
    Clay_String glyph = kind == 0 ? CLAY_STRING("☆") : CLAY_STRING("★"); // ☆ / ★
    CLAY_TEXT(glyph, CLAY_TEXT_CONFIG({ .fontId = FONT_BODY, .fontSize = 17, .textColor = color }));
}

// Linha de habilidade: rótulo à esquerda, 5 estrelas à direita (full + meia).
static void SkillRow(Clay_String label, int full, bool half) {
    CLAY_AUTO_ID({ .layout = { .sizing = { .width = CLAY_SIZING_GROW(0) }, .childAlignment = { .y = CLAY_ALIGN_Y_CENTER } } }) {
        CLAY_TEXT(label, CLAY_TEXT_CONFIG({ .fontId = FONT_BODY, .fontSize = 17, .textColor = C_FADED }));
        CLAY_AUTO_ID({ .layout = { .sizing = { .width = CLAY_SIZING_GROW(0) } } }) {}
        CLAY_AUTO_ID({ .layout = { .childGap = 3 } }) {
            for (int i = 0; i < 5; i++) {
                Star(i < full ? 2 : ((i == full && half) ? 1 : 0));
            }
        }
    }
}

static void SectionTitle(Clay_String title) {
    CLAY_AUTO_ID({ .layout = { .padding = { .top = 22, .bottom = 14 } } }) {
        CLAY_TEXT(title, CLAY_TEXT_CONFIG({ .fontId = FONT_HEAVY, .fontSize = 21, .textColor = C_WHITE }));
    }
}

static void Sidebar(void) {
    CLAY(CLAY_ID("Sidebar"), {
        .layout = {
            .layoutDirection = CLAY_TOP_TO_BOTTOM,
            .sizing = { .width = CLAY_SIZING_FIXED(360), .height = CLAY_SIZING_GROW(0) },
            .padding = { 40, 40, 44, 44 },
            .childGap = 6,
            .childAlignment = { .x = CLAY_ALIGN_X_CENTER },
        },
        .backgroundColor = C_SIDEBAR,
        // Sem clip próprio: o scroll é da página inteira (ver "Page" em CreateLayout).
    }) {
        // Foto de perfil circular
        CLAY(CLAY_ID("Avatar"), {
            .layout = { .sizing = { CLAY_SIZING_FIXED(190), CLAY_SIZING_FIXED(190) } },
            .image = { .imageData = FrameAllocateString(CLAY_STRING("assets/eu.png")) },
            .cornerRadius = CLAY_CORNER_RADIUS(95),
            .border = { .width = { 3, 3, 3, 3 }, .color = C_WHITE },
        }) {}

        CLAY_AUTO_ID({ .layout = { .layoutDirection = CLAY_TOP_TO_BOTTOM, .childAlignment = { .x = CLAY_ALIGN_X_CENTER }, .childGap = 6, .padding = { .top = 22, .bottom = 6 } } }) {
            CLAY_TEXT(CLAY_STRING("Angelo Prebianca"), CLAY_TEXT_CONFIG({ .fontId = FONT_HEAVY, .fontSize = 38, .textColor = C_WHITE }));
            CLAY_TEXT(CLAY_STRING("FULLSTACK DEVELOPER"), CLAY_TEXT_CONFIG({ .fontId = FONT_BODY, .fontSize = 16, .textColor = C_FADED, .letterSpacing = 2 }));
        }

        SectionTitle(CLAY_STRING("EXPERTISE"));
        CLAY_AUTO_ID({ .layout = { .layoutDirection = CLAY_TOP_TO_BOTTOM, .sizing = { .width = CLAY_SIZING_GROW(0) }, .childGap = 7 } }) {
            SkillRow(CLAY_STRING("React"),              5, false); // headline + mais endossado
            SkillRow(CLAY_STRING("Node.js"),            4, true);  // headline
            SkillRow(CLAY_STRING("Java / Spring Boot"), 4, false); // headline + DTI + cert
            SkillRow(CLAY_STRING("Docker"),             4, true);  // DTI + UFPR + ensina
            SkillRow(CLAY_STRING("TypeScript"),         4, false);
            SkillRow(CLAY_STRING("PostgreSQL / SQL"),   4, false);
            SkillRow(CLAY_STRING("Git & GitHub"),       4, true);
            SkillRow(CLAY_STRING("REST APIs"),          4, false);
            SkillRow(CLAY_STRING("HTML & CSS"),         4, true);
            SkillRow(CLAY_STRING("Angular"),            3, true);
        }

        SectionTitle(CLAY_STRING("LANGUAGES"));
        CLAY_AUTO_ID({ .layout = { .layoutDirection = CLAY_TOP_TO_BOTTOM, .sizing = { .width = CLAY_SIZING_GROW(0) }, .childGap = 7 } }) {
            SkillRow(CLAY_STRING("Portuguese"), 5, false);
            SkillRow(CLAY_STRING("English"),    4, true);
        }
    }
}

// --- Conteúdo das abas -----------------------------------------------------

static void TabButton(int index, Clay_String label) {
    bool active = activeTab == index;
    CLAY(CLAY_IDI("Tab", index), { .layout = { .padding = { 6, 6, 6, 10 } } }) {
        Clay_OnHover(HandleTabClick, (void *)(intptr_t)index);
        // cursorPointer: o renderer HTML aplica `cursor: pointer` quando o userData o pede.
        CLAY_TEXT(label, CLAY_TEXT_CONFIG({ .fontId = FONT_HEAVY, .fontSize = 19, .textColor = active ? C_NAV_ON : C_NAV_OFF,
            .userData = FrameAllocateLink((LinkData){ .cursorPointer = true }) }));
        if (active) {
            CLAY_AUTO_ID({ .floating = { .attachTo = CLAY_ATTACH_TO_PARENT, .attachPoints = { .element = CLAY_ATTACH_POINT_LEFT_TOP, .parent = CLAY_ATTACH_POINT_LEFT_BOTTOM } }, .layout = { .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(3) } }, .backgroundColor = C_ACCENT }) {}
        }
    }
}

static void Bullet(Clay_String text) {
    CLAY_AUTO_ID({ .layout = { .sizing = { .width = CLAY_SIZING_GROW(.max = 640) }, .childGap = 10, .padding = { .bottom = 6 } } }) {
        CLAY_TEXT(CLAY_STRING("•"), CLAY_TEXT_CONFIG({ .fontId = FONT_BODY, .fontSize = 16, .textColor = C_ACCENT }));
        CLAY_TEXT(text, CLAY_TEXT_CONFIG({ .fontId = FONT_BODY, .fontSize = 16, .textColor = C_TEXT, .lineHeight = 24 }));
    }
}

static void EntryHeader(Clay_String company, Clay_String date, Clay_String role) {
    // marcador
    CLAY_AUTO_ID({ .layout = { .padding = { .top = 18, .bottom = 8 } } }) {
        CLAY_AUTO_ID({ .layout = { .sizing = { CLAY_SIZING_FIXED(10), CLAY_SIZING_FIXED(10) } }, .backgroundColor = C_ACCENT, .cornerRadius = CLAY_CORNER_RADIUS(5) }) {}
    }
    CLAY_TEXT(company, CLAY_TEXT_CONFIG({ .fontId = FONT_COMPANY, .fontSize = 20, .textColor = C_TEXT }));
    CLAY_TEXT(date, CLAY_TEXT_CONFIG({ .fontId = FONT_BODY, .fontSize = 14, .textColor = C_MUTED }));
    CLAY_AUTO_ID({ .layout = { .padding = { .bottom = 6 } } }) {
        CLAY_TEXT(role, CLAY_TEXT_CONFIG({ .fontId = FONT_ROLE, .fontSize = 19, .textColor = C_TEXT }));
    }
}

static void WorkContent(void) {
    CLAY_TEXT(CLAY_STRING("WORK EXPERIENCE"), CLAY_TEXT_CONFIG({ .fontId = FONT_HEAVY, .fontSize = 24, .textColor = C_TEXT }));
    EntryHeader(CLAY_STRING("Lactec"), CLAY_STRING("Dec 2025 - Present"), CLAY_STRING("DTI Fellow - Industrial Technological Development (Full-time)"));
    Bullet(CLAY_STRING("Build production fullstack web systems with React, Node.js, Java Spring Boot and Docker."));
    Bullet(CLAY_STRING("Back-end development with PostgreSQL, REST APIs and JUnit tests in the SED (Digital Systems & Electronics) sector."));
    Bullet(CLAY_STRING("Contributed to the institution's strategic planning and delivered real solutions for the team."));
    EntryHeader(CLAY_STRING("Lactec"), CLAY_STRING("Jul 2025 - Dec 2025"), CLAY_STRING("Fullstack Technical Intern"));
    Bullet(CLAY_STRING("Full-stack and back-end web development with React.js across internal systems."));
    EntryHeader(CLAY_STRING("Outlier"), CLAY_STRING("May 2024 - Apr 2025"), CLAY_STRING("AI Training Data Analyst (Freelance, Remote)"));
    Bullet(CLAY_STRING("Evaluated and improved AI model outputs, ensuring precise and efficient results."));
    Bullet(CLAY_STRING("Contributed to new AI training projects, increasing data accuracy."));
    EntryHeader(CLAY_STRING("E-commerce Analyst"), CLAY_STRING("Feb 2021 - Apr 2025"), CLAY_STRING("Freelance"));
    Bullet(CLAY_STRING("Managed and optimized e-commerce operations and analytics to improve user experience and engagement."));
}

static void EducationContent(void) {
    CLAY_TEXT(CLAY_STRING("EDUCATION"), CLAY_TEXT_CONFIG({ .fontId = FONT_HEAVY, .fontSize = 24, .textColor = C_TEXT }));
    EntryHeader(CLAY_STRING("Universidade Federal do Paraná"), CLAY_STRING("2024 - 2026"), CLAY_STRING("B.Tech in Systems Analysis & Development - GPA 94.94/100"));
    Bullet(CLAY_STRING("Algorithms & data structures in C (pointers, dynamic memory, linked lists, graphs/Dijkstra, Red-Black trees); relational databases with modeling, normalization, procedures and triggers."));
    Bullet(CLAY_STRING("Fullstack web (Node.js + React; Java Spring Boot microservices with Saga, CQRS and API Gateway; Angular 19), native Android in Kotlin, and DevOps with Docker and CI/CD (GitHub Actions, CALMS)."));
    EntryHeader(CLAY_STRING("Universidade Federal do Paraná"), CLAY_STRING("2015 - 2019"), CLAY_STRING("Bachelor's Degree in Economics"));
    Bullet(CLAY_STRING("Growth & innovation modeling (Solow, Romer, Lucas) with agent-based simulations; econometrics (regression, time series, Monte Carlo); calculus, linear algebra and differential equations applied to forecasting."));
    EntryHeader(CLAY_STRING("Instituto Federal do Paraná (IFPR)"), CLAY_STRING("2012 - 2014"), CLAY_STRING("Technician in Accounting"));
}

static void OtherContent(void) {
    CLAY_TEXT(CLAY_STRING("OTHER ACTIVITIES / INTERESTS"), CLAY_TEXT_CONFIG({ .fontId = FONT_HEAVY, .fontSize = 24, .textColor = C_TEXT }));
    EntryHeader(CLAY_STRING("Teaching - DevOps at UFPR"), CLAY_STRING("2026 - Present"), CLAY_STRING("Co-creator & Docker Instructor"));
    Bullet(CLAY_STRING("Co-created a DevOps elective at the Federal University of Paraná (UFPR) and teach the hands-on Docker module to around 40 students."));
    Bullet(CLAY_STRING("Topics: images vs containers, writing Dockerfiles, image layers, multi-stage builds, slim vs alpine, vulnerabilities and registries - through team-based GitHub challenges and the CALMS framework."));
    Bullet(CLAY_STRING("I see teaching as one of the best ways to learn: nothing exposes a knowledge gap like explaining it to a full classroom."));
    EntryHeader(CLAY_STRING("Open-Source Game Development"), CLAY_STRING("2015 - 2020"), CLAY_STRING("TheForgottenServer (Tibia) Fork"));
    Bullet(CLAY_STRING("Contributed to a multiplayer game server fork - game design, testing and Lua scripting."));
    Bullet(CLAY_STRING("Helped validate a machine-learning bot-detection system (Python, Scikit-learn) by analyzing player behavior."));
    // Link para o GitHub do projeto open-source
    CLAY_AUTO_ID({ .layout = { .padding = { .bottom = 6 } } }) {
        CLAY_TEXT(CLAY_STRING("Open-Source Project Available on Github"), CLAY_TEXT_CONFIG({
            .fontId = FONT_ROLE, .fontSize = 16, .textColor = C_ACCENT,
            .userData = FrameAllocateLink((LinkData){ .link = CLAY_STRING("https://github.com/andersonfaaria/antibot"), .cursorPointer = true }),
        }));
    }
}

// Uma certificação: marcador + título + linha de meta (emissor / data / skills).
static void CertRow(Clay_String name, Clay_String meta) {
    CLAY_AUTO_ID({ .layout = { .padding = { .top = 16, .bottom = 6 } } }) {
        CLAY_AUTO_ID({ .layout = { .sizing = { CLAY_SIZING_FIXED(10), CLAY_SIZING_FIXED(10) } }, .backgroundColor = C_ACCENT, .cornerRadius = CLAY_CORNER_RADIUS(5) }) {}
    }
    CLAY_TEXT(name, CLAY_TEXT_CONFIG({ .fontId = FONT_COMPANY, .fontSize = 19, .textColor = C_TEXT }));
    CLAY_TEXT(meta, CLAY_TEXT_CONFIG({ .fontId = FONT_BODY, .fontSize = 14, .textColor = C_MUTED }));
}

static void CertificationsContent(void) {
    CLAY_TEXT(CLAY_STRING("LICENSES & CERTIFICATIONS"), CLAY_TEXT_CONFIG({ .fontId = FONT_HEAVY, .fontSize = 24, .textColor = C_TEXT }));
    CertRow(CLAY_STRING("React Router 7 IA"),   CLAY_STRING("Rocketseat - Issued Apr 2026"));
    CertRow(CLAY_STRING("NLW Connect - Java"),  CLAY_STRING("Rocketseat - Issued Feb 2025 - Git, Java, Spring Boot"));
    CertRow(CLAY_STRING("JavaScript"),          CLAY_STRING("Rocketseat - Issued May 2024"));
    CertRow(CLAY_STRING("NLW Unite - Node.js"), CLAY_STRING("Rocketseat - Issued Apr 2024 - Node.js"));
    CertRow(CLAY_STRING("HTML & CSS"),          CLAY_STRING("Rocketseat - Issued Apr 2024"));
    CertRow(CLAY_STRING("NLW IA"),              CLAY_STRING("Rocketseat - Issued Sep 2023 - Node.js, Tailwind, AI"));
    CertRow(CLAY_STRING("Discover"),            CLAY_STRING("Rocketseat - Issued Jul 2023"));
}

static void MainContent(void) {
    CLAY(CLAY_ID("Main"), {
        .layout = {
            .layoutDirection = CLAY_TOP_TO_BOTTOM,
            .sizing = { .width = CLAY_SIZING_GROW(0) }, // altura = conteúdo natural (página rola)
        },
    }) {
        // Barra de abas
        CLAY(CLAY_ID("Tabs"), {
            .layout = {
                .sizing = { .width = CLAY_SIZING_GROW(0) },
                .childGap = 36,
                .childAlignment = { .x = CLAY_ALIGN_X_CENTER },
                .padding = { 48, 64, 40, 14 },
            },
            .border = { .width = { .bottom = 1 }, .color = C_DIVIDER },
        }) {
            CLAY_AUTO_ID({ .layout = { .sizing = { .width = CLAY_SIZING_GROW(0) } } }) {}
            TabButton(0, CLAY_STRING("WORK EXPERIENCE"));
            TabButton(1, CLAY_STRING("EDUCATION"));
            TabButton(2, CLAY_STRING("CERTIFICATIONS"));
            TabButton(3, CLAY_STRING("OTHER INTERESTS"));
            CLAY_AUTO_ID({ .layout = { .sizing = { .width = CLAY_SIZING_GROW(0) } } }) {}
        }
        // Conteúdo (sem clip próprio: rola junto com a página)
        CLAY(CLAY_ID("Content"), {
            .layout = {
                .layoutDirection = CLAY_TOP_TO_BOTTOM,
                .sizing = { .width = CLAY_SIZING_GROW(0) },
                .padding = { 80, 80, 48, 64 },
                .childGap = 2,
            },
        }) {
            if (activeTab == 0) WorkContent();
            else if (activeTab == 1) EducationContent();
            else if (activeTab == 2) CertificationsContent();
            else OtherContent();
        }
    }
}

Clay_RenderCommandArray CreateLayout(void) {
    Clay_BeginLayout();
    // Page: ÚNICO container de scroll (vertical), do tamanho da viewport.
    // A página inteira rola — sidebar e conteúdo se movem juntos.
    CLAY(CLAY_ID("Page"), {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0) },
        },
        .clip = { .vertical = true, .childOffset = Clay_GetScrollOffset() },
    }) {
        // Root: duas colunas. Altura = conteúdo natural, com mínimo = viewport
        // para a sidebar roxa sempre preencher a tela mesmo com pouco conteúdo.
        CLAY(CLAY_ID("Root"), {
            .layout = {
                .layoutDirection = CLAY_LEFT_TO_RIGHT,
                .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_FIT(.min = (float)windowHeight) },
            },
            .backgroundColor = C_TRANSPARENT,
        }) {
            Sidebar();
            MainContent();
        }
    }
    return Clay_EndLayout(0);
}

// --- Exports WASM ----------------------------------------------------------
CLAY_WASM_EXPORT("SetScratchMemory") void SetScratchMemory(void *memory) {
    frameArena.memory = memory;
}

CLAY_WASM_EXPORT("UpdateDrawFrame") Clay_RenderCommandArray UpdateDrawFrame(
        float width, float height, float mouseWheelX, float mouseWheelY,
        float mousePositionX, float mousePositionY, bool isTouchDown, bool isMouseDown,
        bool arrowKeyDownPressedThisFrame, bool arrowKeyUpPressedThisFrame,
        bool dKeyPressedThisFrame, float deltaTime) {
    (void)arrowKeyDownPressedThisFrame; (void)arrowKeyUpPressedThisFrame; (void)dKeyPressedThisFrame;
    frameArena.offset = 0;
    windowWidth = width;
    windowHeight = height;
    Clay_SetLayoutDimensions((Clay_Dimensions){ width, height });
    Clay_SetPointerState((Clay_Vector2){ mousePositionX, mousePositionY }, isMouseDown || isTouchDown);
    Clay_UpdateScrollContainers(true, (Clay_Vector2){ mouseWheelX, mouseWheelY }, deltaTime);
    return CreateLayout();
}

// Dummy main() para satisfazer toolchains; o entrypoint real é UpdateDrawFrame.
int main(void) { return 0; }
