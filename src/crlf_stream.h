#ifndef CRLF_STREAM_H
#define CRLF_STREAM_H

#include <Arduino.h>

/**
 * Stream decorator that terminates bare line feeds with a carriage return.
 *
 * Terminals are not consistent about a lone '\n': a serial emulator
 * (picocom, minicom, screen, PuTTY...) just moves the cursor down and keeps
 * the column, so any multi line text ends up shifted (staircase effect),
 * while a telnet client usually gets the LF translated into CRLF by the
 * local tty (ONLCR), hiding the problem. Both channels of the CLI now emit
 * the same bytes, so a logo or a table written with "\n" only renders the
 * same over serial and over telnet.
 *
 * Already correct "\r\n" sequences are passed through untouched, so the
 * decorator is harmless for the Shellminator output and for the
 * Stream::println based code, which already sends CRLF.
 */
class WCLICRLFStream : public Stream {
 public:
  explicit WCLICRLFStream(Stream *sink) : sink_(sink) {}

  /// Forgets the last emitted byte, so a new session cannot inherit the
  /// state of the previous one.
  void resetLineState() { last_ = 0; }

  int available() override { return sink_->available(); }
  int read() override { return sink_->read(); }
  int peek() override { return sink_->peek(); }
  void flush() override { sink_->flush(); }

  size_t write(uint8_t data) override {
    if (data == '\n' && last_ != '\r') {
      last_ = data;
      if (sink_->write((uint8_t)'\r') != 1) return 0;
      return sink_->write(data) == 1 ? 2 : 0;
    }
    last_ = data;
    return sink_->write(data);
  }

  size_t write(const uint8_t *data, size_t size) override {
    size_t written = 0;
    size_t run = 0;  // start of the block still to be forwarded
    for (size_t i = 0; i < size; i++) {
      if (data[i] == '\n' && last_ != '\r') {
        if (i > run) written += sink_->write(data + run, i - run);
        written += sink_->write((const uint8_t *)"\r", 1);
        run = i;  // the '\n' goes out with the next block
      }
      last_ = data[i];
    }
    if (size > run) written += sink_->write(data + run, size - run);
    return written;
  }

 private:
  Stream *sink_;
  uint8_t last_ = 0;
};

#endif  // CRLF_STREAM_H
