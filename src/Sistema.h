#pragma once
#include <QString>

// Integração com o Windows: instalação na pasta do usuário, iniciar com o Windows e chave protegida (DPAPI).
namespace Sistema {
QString installPath();
bool isInstalledCopy();
bool installSelf(QString &error);
bool autostartEnabled();
void setAutostart(bool on, const QString &exe);
QString protect(const QString &secret);   // DPAPI: só esta conta do Windows consegue ler
QString unprotect(const QString &blob);
}
