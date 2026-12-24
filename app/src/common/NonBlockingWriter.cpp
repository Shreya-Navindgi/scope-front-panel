#include "common/NonBlockingWriter.h"

#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

namespace scope {

NonBlockingWriter::NonBlockingWriter(int descriptor)
    : m_descriptor(descriptor)
{
    struct stat info {};
    if (::fstat(descriptor, &info) != 0)
        return;
    m_isSocket = S_ISSOCK(info.st_mode);
    if (S_ISFIFO(info.st_mode)) {
        // Opened again, because non-blocking mode set on the original would also
        // apply to every other program that shares it.
        const QByteArray path = "/proc/self/fd/" + QByteArray::number(descriptor);
        const int own = ::open(path.constData(), O_WRONLY | O_NONBLOCK | O_CLOEXEC);
        if (own >= 0) {
            m_descriptor = own;
            m_owned = true;
        }
    }
}

NonBlockingWriter::~NonBlockingWriter()
{
    if (m_owned)
        ::close(m_descriptor);
}

bool NonBlockingWriter::write(const QByteArray &line)
{
    if (!m_rest.isEmpty()) {
        const qsizetype sent = writeSome(m_rest);
        if (sent > 0)
            m_rest.remove(0, sent);
        if (!m_rest.isEmpty())
            return false;
    }
    const qsizetype sent = writeSome(line);
    if (sent <= 0)
        return false;
    m_rest = line.mid(sent);
    return true;
}

qsizetype NonBlockingWriter::writeSome(const QByteArray &data)
{
    if (m_isSocket)
        return ::send(m_descriptor, data.constData(), std::size_t(data.size()),
                      MSG_DONTWAIT | MSG_NOSIGNAL);
    // A pipe of our own never waits: it takes a whole short line or none of it.
    // Anything else is asked for space first.
    pollfd request{m_descriptor, POLLOUT, 0};
    if (!m_owned && (::poll(&request, 1, 0) != 1 || !(request.revents & POLLOUT)))
        return -1;
    return ::write(m_descriptor, data.constData(), std::size_t(data.size()));
}

} // namespace scope
