#pragma once

#include <QByteArray>

namespace scope {

// Writes whole lines to a terminal, file, pipe or socket without ever waiting
// for the reader. The caller must ignore SIGPIPE.
class NonBlockingWriter
{
public:
    explicit NonBlockingWriter(int descriptor);
    ~NonBlockingWriter();
    NonBlockingWriter(const NonBlockingWriter &) = delete;
    NonBlockingWriter &operator=(const NonBlockingWriter &) = delete;

    // False if the line was dropped. Lines must be shorter than PIPE_BUF (4096).
    bool write(const QByteArray &line);

private:
    qsizetype writeSome(const QByteArray &data);

    int m_descriptor;
    bool m_owned = false;
    bool m_isSocket = false;
    QByteArray m_rest; // of a line that a socket took only in part
};

} // namespace scope
