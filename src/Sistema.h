#pragma once
#include <QString>

// Integração com o sistema: instalação na pasta do usuário, iniciar com o computador e chave protegida (DPAPI no Windows).
namespace Sistema {
QString installPath();
bool isInstalledCopy();
bool installSelf(QString &error);
bool autostartEnabled();
void setAutostart(bool on, const QString &exe);
QString protect(const QString &secret);   // DPAPI: só esta conta do Windows consegue ler
QString unprotect(const QString &blob);
void lockDown(const QString &settingsFile); // Linux: arquivo de configuração só para o dono
}
