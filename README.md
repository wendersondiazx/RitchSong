# Forkut RichSong

Programa para Windows que fica rodando em segundo plano, perto do relógio, e envia para um servidor a música que está tocando no **aplicativo do Spotify** do computador. Escrito em C++17 com Qt 6.

Ele não pede login do Spotify, não usa a API do Spotify e não lê nada da sua conta. Lê só o que o próprio Windows já mostra sobre a música que está tocando.

## Por que ele existe

O RichSong nasceu no **Forkut**, uma rede social pessoal inspirada no velho Orkut. O perfil de cada pessoa tem um cartão "ouvindo agora", e a gente queria que ele mostrasse a música do Spotify em tempo real.

Os caminhos óbvios não funcionaram:

- **API do Spotify:** apps em modo de desenvolvimento só aceitam uma lista pequena de contas liberadas à mão, e a liberação para o público é demorada. Para um projeto pessoal, isso trava todo mundo que não está na lista.
- **Extensão de navegador:** funcionava, mas só com o Spotify Web aberto numa aba, e quase todo mundo usa o aplicativo de desktop. Instalar uma extensão "sem compactação" também espantava as pessoas.
- **Last.fm:** depende de mais uma conta e de um scrobbler configurado.

A solução foi um programinha que roda no computador, lê a música do aplicativo do Spotify pelo próprio Windows e manda para o servidor só o mínimo: nome da música, artista, se está tocando e a posição. Sem cota de API, sem extensão, sem senha.

Esta é a versão aberta do código, sem nenhum endereço fixo. Você aponta para o servidor que quiser e implementa os três endpoints descritos abaixo.

## Como ele funciona

- **Leitura da música:** usa os controles de mídia do Windows (*System Media Transport Controls*, via C++/WinRT), os mesmos do painel de volume e da tela de bloqueio. Eles informam título, artista, play/pausa, posição e duração. Só são consideradas sessões cujo app tem "Spotify" no identificador.
- **Plano B:** se o programa for compilado sem C++/WinRT, ou não houver sessão de mídia, ele usa o título da janela do `Spotify.exe`. Enquanto toca, o título é "Artista - Música"; pausado, volta a ser "Spotify Premium".
- **Leitura numa thread separada:** as chamadas WinRT são bloqueantes, então a leitura acontece numa `QThread` a cada 4 segundos e a interface nunca trava.
- **Envio:** manda a cada mudança (outra música, play ou pausa) e, enquanto toca, repete a cada 30 segundos. Em erro de rede, espera cada vez mais entre as tentativas (de 10 s até 5 min).
- **Conexão com a conta (pareamento):** na primeira vez, o app pede um código ao servidor e abre o navegador numa página de confirmação. A pessoa, já logada no site, confirma, e o app recebe uma chave. Ninguém copia e cola senha ou token.
- **Chave guardada com segurança:** fica no registro do usuário (`HKCU\Software\RichSong\RichSong`), cifrada com DPAPI (`CryptProtectData`). Só a mesma conta do Windows consegue ler.
- **Bandeja:** status atual, abrir perfil, conectar outra conta, iniciar com o Windows e sair. Os avisos usam as notificações nativas.
- **Uma cópia por vez:** com `QLocalServer`. Abrir de novo só avisa a cópia que já está rodando.
- **Instalação sem administrador:** em `%LOCALAPPDATA%\RichSong`, com inicialização automática em `HKCU\...\Run`. Pelo instalador (Inno Setup) ou sozinho: se for aberto de outra pasta, como Downloads, ele se copia para lá.

## O que o servidor precisa ter

Todas as requisições usam `PUT` com corpo JSON. O app nunca envia cookies.

### 1. Iniciar o pareamento

`PUT /api/music/desktop`

```json
{ "action": "start", "name": "NOME-DO-PC" }
```

Resposta:

```json
{ "ok": true, "code": "ABCD-EFGH", "device": "<64 hex: segredo do aparelho>",
  "url": "https://seu-servidor/pagina-de-confirmacao?codigo=ABCD-EFGH", "interval": 3, "expires": 1765000000 }
```

O app abre `url` no navegador. O servidor mostra o código e um botão de confirmar para a pessoa logada. Guarde só o hash do `device`.

### 2. Esperar a confirmação

`PUT /api/music/desktop`

```json
{ "action": "poll", "code": "ABCD-EFGH", "device": "<o segredo recebido>" }
```

Respostas possíveis:

- `{"status":"pending"}`: ainda não confirmou.
- `{"status":"expired"}`: código vencido, já usado ou segredo errado.
- `{"status":"ok","token":"<chave>","username":"fulano","profile":"https://seu-servidor/perfil"}`: entregue uma única vez.

O app aceita chaves no formato `<id numérico>.<64 hex>`.

### 3. Enviar a música

`PUT /api/music/bridge` com o cabeçalho `X-RichSong-Key: <chave>`

```json
{ "track": "Tempo Perdido", "artist": "Legião Urbana", "playing": true,
  "duration_ms": 300000, "progress_ms": 61000, "via": "desktop" }
```

O app trata as respostas assim:

- `200`: tudo certo.
- `401`: chave revogada; o app esquece a chave e oferece conectar de novo.
- `422`: dados recusados; o app não reenvia a mesma música.
- `429` ou outros erros: o app tenta de novo mais tarde.

O app não envia link nem capa da faixa, porque os controles de mídia do Windows não informam o ID do Spotify. Se quiser mostrar link e capa, procure "música + artista" no catálogo do Spotify do lado do servidor, com o token do próprio app (*client credentials*), que não tem limite de usuários.

## Compilar

Requisitos no Windows:

- Visual Studio 2022 com "Desenvolvimento para desktop com C++" (para C++/WinRT);
- Qt 6.5 ou mais novo para MSVC 2022 64-bit;
- CMake;
- Inno Setup 6 (opcional, só para gerar o instalador).

```powershell
.\compilar.ps1 -Qt C:\Qt\6.8.0\msvc2022_64
```

Resultado:

- o programa e as DLLs do Qt ficam em `build\deploy`;
- o instalador fica em `dist\RichSong-Instalador.exe`.

Fora do MSVC (por exemplo, MinGW), o projeto compila sem os controles de mídia e usa só o título da janela.

## Opções de linha de comando

| Opção | O que faz |
|---|---|
| `--servidor URL` | Endereço do servidor (só `https://`, ou `http://localhost` / `http://127.0.0.1` para testes). Sem ela, o app usa o último salvo ou pergunta. |
| `--reconectar` | Esquece a chave atual e faz o pareamento de novo. |
| `--sem-instalar` | Roda da pasta atual, sem se copiar e sem ligar a inicialização automática. |
| `--desinstalar` | Remove a inicialização automática e apaga a configuração. |

## Estrutura

```
src/main.cpp       argumentos, cópia única, instalação, escolha do servidor
src/App.*          bandeja, pareamento e laço de envio
src/Player.*       leitura do Spotify (controles de mídia do Windows + título da janela)
src/Servidor.*     cliente HTTP (PUT JSON)
src/Sistema.*      instalação, iniciar com o Windows, DPAPI
recursos/          ícone, versão do executável (.rc) e recursos do Qt
instalador.iss     instalador Inno Setup (sem administrador)
compilar.ps1       compila, roda windeployqt e gera o instalador
```

## Privacidade

O app envia só o nome da música, o artista, se está tocando e a posição. Nada mais sai do computador. Não lê arquivos, histórico, conta do Spotify nem outras janelas além da do próprio Spotify.
