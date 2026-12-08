<div align="center">

# 🎵 Forkut RichSong

**Your music. Your profile. In real time.**

Uma aplicação desktop leve, nativa e independente para compartilhar
o que você está ouvindo no Spotify em tempo real.

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Qt](https://img.shields.io/badge/Qt-6-41CD52?style=for-the-badge&logo=qt&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-Desktop-0078D4?style=for-the-badge&logo=windows&logoColor=white)
![Spotify](https://img.shields.io/badge/Spotify-Compatible-1ED760?style=for-the-badge&logo=spotify&logoColor=white)

![Open Source](https://img.shields.io/badge/Source-Open-2ea44f?style=flat-square)
![Architecture](https://img.shields.io/badge/Architecture-Native-blue?style=flat-square)
![Privacy](https://img.shields.io/badge/Privacy-First-success?style=flat-square)
![Spotify API](https://img.shields.io/badge/Spotify_API-Not_Required-red?style=flat-square)
![Platform](https://img.shields.io/badge/Platform-x64-lightgrey?style=flat-square)

<br>

[![Forkut](https://img.shields.io/badge/Conheça_o_Forkut-forkut.net-EC4899?style=for-the-badge)](https://forkut.net)

[Visão geral](#-visão-geral) •
[Recursos](#-recursos) •
[Arquitetura](#-arquitetura) •
[Integração](#-integração-com-servidores) •
[Compilação](#-compilação) •
[Privacidade](#-privacidade)

</div>

---

## 📖 Visão geral

O **Forkut RichSong** é uma aplicação desktop para Windows,
desenvolvida em **C++17 e Qt 6**, que identifica a música
reproduzida pelo aplicativo nativo do Spotify e disponibiliza
essas informações para um servidor remoto.

A aplicação funciona silenciosamente em segundo plano,
integrada à bandeja do sistema, utilizando os próprios
recursos de gerenciamento de mídia do Windows.

> [!IMPORTANT]
> O RichSong não utiliza a API do Spotify, não solicita
> credenciais da plataforma e não precisa de extensões
> de navegador para funcionar.

Esta é a implementação aberta do RichSong, sem dependência
obrigatória da infraestrutura do Forkut. Qualquer desenvolvedor
pode integrá-la ao seu próprio projeto.

---

## 🌐 O projeto Forkut

O [Forkut](https://forkut.net) é uma rede social independente
inspirada no clássico Orkut, desenvolvida com foco em
comunidades, interação social, personalização e comunicação
em tempo real.

O RichSong nasceu da necessidade de disponibilizar uma
integração musical acessível a todos os usuários, sem depender
das limitações impostas por serviços externos.

### Por que desenvolver uma solução própria?

| Solução | Limitação |
| :--- | :--- |
| Spotify Web API | Restrições de acesso e aprovação para uso público. |
| Extensão de navegador | Dependência do Spotify Web e de uma extensão instalada. |
| Last.fm | Necessidade de uma conta adicional e configuração de scrobbler. |
| **RichSong** | **Comunicação direta com o sistema operacional, sem essas dependências.** |

O objetivo é simples: permitir que o usuário compartilhe
o que está ouvindo, sem complicações.

---

## ✨ Recursos

- 🎵 Detecção automática da música reproduzida no Spotify.
- ⚡ Envio de alterações de reprodução ao servidor.
- 🖥️ Aplicação desktop nativa em C++.
- 🔐 Armazenamento de credenciais protegido por DPAPI.
- 🔗 Pareamento de conta diretamente pelo navegador.
- 🔄 Reconexão automática em caso de falhas de rede.
- 📡 Comunicação HTTP com payloads JSON.
- 🧵 Processamento assíncrono em thread dedicada.
- 📌 Integração com a bandeja do Windows.
- 🚀 Inicialização automática com o sistema operacional.
- 📦 Instalação sem privilégios administrativos.
- 🛡️ Controle de instância única.
- 🌍 Compatibilidade com servidores personalizados.
- 🔒 Nenhum acesso às credenciais do Spotify.

---

## 🏗️ Arquitetura

O RichSong utiliza os controles de mídia disponibilizados
nativamente pelo Windows através do
**Global System Media Transport Controls (GSMTC)**.

```mermaid
flowchart TD
    A[Spotify Desktop] --> B[Windows Media Transport Controls]
    B --> C[RichSong Player]
    A -. Fallback .-> D[Window Title Detection]
    D --> C
    C --> E[Dedicated QThread]
    E --> F[Playback State Manager]
    F --> G[RichSong HTTP Client]
    G -->|HTTPS / JSON| H[Remote Server]
    H --> I[User Profile]
```

A aplicação não intercepta o áudio, não injeta código no
Spotify e não modifica seus arquivos.

### Tecnologias utilizadas

| Tecnologia | Responsabilidade |
| :--- | :--- |
| **C++17** | Linguagem principal da aplicação. |
| **Qt 6** | Interface, networking e gerenciamento de threads. |
| **C++/WinRT** | Integração com os controles de mídia do Windows. |
| **Win32 API** | Integração com recursos nativos do sistema. |
| **DPAPI** | Proteção local das credenciais. |
| **CMake** | Configuração e gerenciamento da compilação. |
| **Inno Setup** | Distribuição e instalação. |

---

## ⚙️ Funcionamento interno

### Detecção de reprodução

O RichSong consulta as sessões de mídia do Windows,
considerando exclusivamente aquelas cujo identificador
corresponde ao Spotify.

As informações disponíveis incluem:

- Título da música.
- Nome do artista.
- Estado de reprodução.
- Posição atual.
- Duração total da faixa.

Caso os controles de mídia não estejam disponíveis,
a aplicação utiliza o título da janela do `Spotify.exe`
como mecanismo alternativo de detecção.

> [!NOTE]
> O mecanismo alternativo possui informações mais limitadas
> que a integração nativa via C++/WinRT.

### Processamento assíncrono

As operações de leitura são executadas em uma `QThread`
dedicada, evitando o bloqueio da interface durante
as consultas ao sistema operacional.

| Operação | Intervalo |
| :--- | :--- |
| Consulta de reprodução | 4 segundos |
| Alteração de música | Envio após detecção |
| Alteração de play/pause | Envio após detecção |
| Atualização periódica | 30 segundos |
| Reconexão após falha | 10 segundos a 5 minutos |

O mecanismo de reconexão utiliza intervalos progressivos,
reduzindo requisições desnecessárias durante períodos
de indisponibilidade do servidor.

---

## 🔐 Autenticação e pareamento

O RichSong utiliza um fluxo de autorização por dispositivo,
eliminando a necessidade de inserir senhas diretamente
na aplicação desktop.

```mermaid
sequenceDiagram
    participant A as RichSong
    participant S as Servidor
    participant U as Usuário / Navegador

    A->>S: Solicita código de pareamento
    S-->>A: Código temporário + segredo
    A->>U: Abre página de autorização
    U->>S: Confirma dispositivo
    A->>S: Consulta autorização
    S-->>A: Token de acesso
    A->>A: Protege token com DPAPI
    A->>S: Envia informações musicais
```

A chave de acesso é armazenada no registro do Windows:

```text
HKCU\Software\RichSong\RichSong
```

Sua proteção é realizada através da função
`CryptProtectData`, utilizando a infraestrutura
criptográfica nativa do Windows.

---

## 🔌 Integração com servidores

O RichSong pode ser conectado a qualquer servidor
que implemente o protocolo descrito nesta seção.

Não existe um endereço de servidor obrigatório
ou fixado no código-fonte.

### Protocolo

| Propriedade | Valor |
| :--- | :--- |
| Transporte | HTTPS |
| Método HTTP | PUT |
| Formato | JSON |
| Content-Type | application/json |
| Autenticação | X-RichSong-Key |
| Cookies | Não utilizados |

### Endpoints

| Método | Endpoint | Responsabilidade |
| :--- | :--- | :--- |
| `PUT` | `/api/music/desktop` | Iniciar pareamento |
| `PUT` | `/api/music/desktop` | Consultar autorização |
| `PUT` | `/api/music/bridge` | Atualizar reprodução |

### 01 — Iniciar pareamento

```http
PUT /api/music/desktop
Content-Type: application/json
```

**Request**

```json
{
    "action": "start",
    "name": "NOME-DO-PC"
}
```

**Response**

```json
{
    "ok": true,
    "code": "ABCD-EFGH",
    "device": "<64 hex>",
    "url": "https://seu-servidor/confirmacao?codigo=ABCD-EFGH",
    "interval": 3,
    "expires": 1765000000
}
```

O servidor deve disponibilizar uma página de confirmação
para o usuário autenticado.

> [!CAUTION]
> Armazene apenas o hash do segredo do dispositivo.
> Os códigos de pareamento devem possuir validade limitada,
> proteção contra tentativas excessivas e utilização única.

### 02 — Consultar autorização

```http
PUT /api/music/desktop
Content-Type: application/json
```

**Request**

```json
{
    "action": "poll",
    "code": "ABCD-EFGH",
    "device": "<segredo-do-dispositivo>"
}
```

**Possíveis respostas**

Aguardando autorização:

```json
{
    "status": "pending"
}
```

Código expirado ou inválido:

```json
{
    "status": "expired"
}
```

Dispositivo autorizado:

```json
{
    "status": "ok",
    "token": "<chave-de-acesso>",
    "username": "usuario",
    "profile": "https://seu-servidor/perfil"
}
```

O formato esperado para o token é:

```text
<id numérico>.<64 caracteres hexadecimais>
```

O token deve ser entregue apenas uma vez.

### 03 — Atualizar reprodução

```http
PUT /api/music/bridge
Content-Type: application/json
X-RichSong-Key: <token>
```

**Request**

```json
{
    "track": "Tempo Perdido",
    "artist": "Legião Urbana",
    "playing": true,
    "duration_ms": 300000,
    "progress_ms": 61000,
    "via": "desktop"
}
```

### Códigos de resposta

| HTTP | Status | Comportamento |
| :--- | :--- | :--- |
| `200` | OK | Reprodução atualizada. |
| `401` | Unauthorized | Remove a chave e solicita novo pareamento. |
| `422` | Unprocessable Content | Descarta o envio recusado. |
| `429` | Too Many Requests | Aguarda antes de tentar novamente. |
| `5xx` | Server Error | Inicia o mecanismo de reconexão. |

### Metadados adicionais

Os controles de mídia do Windows não disponibilizam
o identificador original da faixa no Spotify.

Caso seja necessário apresentar capas de álbuns,
links ou outros metadados, o servidor pode realizar
uma consulta complementar ao catálogo do Spotify
utilizando o fluxo `Client Credentials`, sujeito
às regras e limites da API.

Essa integração é opcional e independente do RichSong.

---

## 🛠️ Compilação

### Requisitos

![Visual Studio](https://img.shields.io/badge/Visual_Studio-2022-5C2D91?style=flat-square&logo=visualstudio)
![Qt](https://img.shields.io/badge/Qt-6.5+-41CD52?style=flat-square&logo=qt)
![CMake](https://img.shields.io/badge/CMake-Required-064F8C?style=flat-square&logo=cmake)
![Inno Setup](https://img.shields.io/badge/Inno_Setup-6-orange?style=flat-square)

- Windows com ambiente de desenvolvimento C++.
- Visual Studio 2022 com desenvolvimento desktop C++.
- Qt 6.5 ou superior para MSVC 2022 x64.
- CMake.
- Inno Setup 6, opcional para geração do instalador.

### Build automatizado

Execute no PowerShell:

```powershell
.\compilar.ps1 -Qt C:\Qt\6.8.0\msvc2022_64
```

### Artefatos gerados

```text
build/
└── deploy/
    ├── RichSong.exe
    └── Dependências do Qt

dist/
└── RichSong-Instalador.exe
```

> [!NOTE]
> Compilações realizadas fora do MSVC, como MinGW,
> utilizam exclusivamente o mecanismo alternativo
> de detecção pelo título da janela.

---

## 💻 Interface de linha de comando

| Argumento | Descrição |
| :--- | :--- |
| `--servidor URL` | Define o endereço do servidor remoto. |
| `--reconectar` | Remove a chave atual e inicia novo pareamento. |
| `--sem-instalar` | Executa sem instalação ou inicialização automática. |
| `--desinstalar` | Remove a configuração e a inicialização automática. |

### Exemplos

Conectar a um servidor personalizado:

```powershell
.\RichSong.exe --servidor https://seu-servidor.com
```

Executar em ambiente de desenvolvimento:

```powershell
.\RichSong.exe --servidor http://localhost:8080 --sem-instalar
```

Reconectar uma conta:

```powershell
.\RichSong.exe --reconectar
```

> [!IMPORTANT]
> Conexões HTTP sem criptografia são permitidas
> exclusivamente para `localhost` e `127.0.0.1`.

---

## 📂 Estrutura do projeto

```text
RichSong/
│
├── src/
│   ├── main.cpp
│   ├── App.*
│   ├── Player.*
│   ├── Servidor.*
│   └── Sistema.*
│
├── recursos/
│
├── instalador.iss
├── compilar.ps1
├── CMakeLists.txt
└── README.md
```

| Componente | Responsabilidade |
| :--- | :--- |
| `main.cpp` | Inicialização, argumentos e controle de instância. |
| `App.*` | Bandeja, pareamento e gerenciamento de reprodução. |
| `Player.*` | Integração com Spotify e controles de mídia. |
| `Servidor.*` | Comunicação HTTP e processamento JSON. |
| `Sistema.*` | Instalação, inicialização automática e DPAPI. |
| `recursos/` | Recursos visuais e informações do executável. |
| `instalador.iss` | Configuração do instalador Windows. |
| `compilar.ps1` | Automação de build e distribuição. |

---

## 📦 Instalação

O RichSong é instalado no diretório do próprio usuário:

```text
%LOCALAPPDATA%\RichSong
```

A inicialização automática utiliza:

```text
HKCU\Software\Microsoft\Windows\CurrentVersion\Run
```

Não são necessários privilégios administrativos.

O controle de instância única é realizado através
de `QLocalServer`, impedindo a execução simultânea
de múltiplas cópias da aplicação.

---

## 🛡️ Privacidade

**Privacidade não é um recurso adicional. É parte da arquitetura.**

O RichSong foi projetado para transmitir apenas as
informações necessárias ao funcionamento da integração.

| Informação | Coletada |
| :--- | :---: |
| Nome da música | ✅ |
| Nome do artista | ✅ |
| Estado de reprodução | ✅ |
| Posição e duração | ✅ |
| Nome do computador durante o pareamento | ✅ |
| Senha do Spotify | ❌ |
| Histórico da conta | ❌ |
| Playlists pessoais | ❌ |
| Arquivos pessoais | ❌ |
| Áudio reproduzido | ❌ |
| Cookies do navegador | ❌ |
| Conteúdo de outras aplicações | ❌ |

A aplicação utiliza um segredo temporário durante
o pareamento e uma chave de acesso nas comunicações
autenticadas com o servidor configurado.

---

## 🤝 Contribuições

Contribuições, sugestões, melhorias e correções
são bem-vindas.

Caso encontre algum problema, abra uma **Issue**
descrevendo o comportamento encontrado e, se possível,
inclua informações sobre o ambiente de execução.

Pull Requests também são bem-vindos.

---

## 📄 Aviso legal

O RichSong é um projeto independente e não possui
afiliação, patrocínio ou associação oficial com
Spotify AB, Microsoft Corporation ou The Qt Company.

As marcas mencionadas pertencem aos seus
respectivos proprietários.

---

<div align="center">

### Built for music. Designed for privacy.

Desenvolvido por **Wenderson Dias**

Originalmente desenvolvido para o ecossistema **Forkut**.

<br>

[![Forkut](https://img.shields.io/badge/Forkut-Visitar_plataforma-EC4899?style=for-the-badge)](https://forkut.net)
[![GitHub](https://img.shields.io/badge/GitHub-Desenvolvedor-181717?style=for-the-badge&logo=github)](https://github.com/welabsdev)

<br>

<sub>Forkut RichSong — Native desktop music presence.</sub>

</div>
