#pragma once

#include <streambuf>
#include <string>
#include <functional>
#include <QString>

/**
 * A std::streambuf that accumulates characters into lines and
 * fires a callback for each completed line (including the '\n').
 * Used to redirect std::cout / std::cerr into Qt widgets.
 */
class LogStreamBuf : public std::streambuf {
public:
    using Callback = std::function<void(const QString &)>;

    explicit LogStreamBuf(Callback cb) : m_cb(std::move(cb)) {}

protected:
    int overflow(int c) override {
        if (c == EOF)
            return EOF;
        char ch = static_cast<char>(static_cast<unsigned char>(c));
        m_buf += ch;
        if (ch == '\n') {
            m_cb(QString::fromStdString(m_buf));
            m_buf.clear();
        }
        return c;
    }

    std::streamsize xsputn(const char *s, std::streamsize n) override {
        for (std::streamsize i = 0; i < n; ++i)
            overflow(static_cast<unsigned char>(s[i]));
        return n;
    }

private:
    Callback    m_cb;
    std::string m_buf;
};
