#pragma once

#include <QProcess>
#include <QString>

#include <memory>

namespace pointer {

bool writeTheme(const QString &folder, const QString &inherits, const QString &kind);
void restore();
bool isOurs();
int guard(const QString &kind);

} // namespace pointer

class PointerSwap
{
public:
    ~PointerSwap();
    void start(const QString &kind);
    void set(bool swapped);

private:
    std::unique_ptr<QProcess> m_guard;
    bool m_swapped = true;
};
