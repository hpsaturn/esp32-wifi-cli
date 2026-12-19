#ifndef TELNET_STREAM_H
#define TELNET_STREAM_H

#ifndef DISABLE_CLI_TELNET

#include <WiFi.h>

/**
 * Minimal Stream implementation over a WiFiServer with TELNET option
 * filtering.
 *
 * Shellminator v3 dropped the WiFiServer constructor and moved the TCP
 * server support to Shellminator-TcpSocket, but that class has no way to
 * stop listening again. This small adapter keeps the enable/disable
 * semantics of the WiFi CLI (server.start()/end()) and only has to
 * provide the Stream interface that Shellminator consumes.
 */
class WCLITelnetStream : public Stream {
 public:
  explicit WCLITelnetStream(uint16_t port) : server(port) {}

  void begin() {
    server.begin();
    server.setNoDelay(true);
  }

  void stop() {
    client.stop();
    server.stop();
    connected_ = false;
    resetRx();
  }

  /// Accepts a new client and decodes the pending socket data.
  /// @return true when a new client just connected.
  bool poll() {
    if (!client.connected()) {
      client.stop();
      client = server.accept();
      connected_ = (bool)client;
      resetRx();
      if (!connected_) return false;
      client.setNoDelay(true);
      return true;
    }
    pump();
    return false;
  }

  bool isConnected() { return connected_ && client.connected(); }

  WiFiClient* getClient() { return &client; }

  int available() override { pump(); return count(); }

  int read() override {
    pump();
    if (count() == 0) return -1;
    uint8_t data = rx_[tail_];
    tail_ = (tail_ + 1) % RX_SIZE;
    return data;
  }

  int peek() override {
    pump();
    if (count() == 0) return -1;
    return rx_[tail_];
  }

  void flush() override { client.flush(); }

  size_t write(uint8_t data) override { return client.write(data); }

  size_t write(const uint8_t *data, size_t size) override { return client.write(data, size); }

 private:
  static const int RX_SIZE = 128;

  WiFiServer server;
  WiFiClient client;
  bool connected_ = false;
  uint8_t rx_[RX_SIZE];
  int head_ = 0;
  int tail_ = 0;
  uint8_t iacState_ = 0;

  int count() { return (head_ + RX_SIZE - tail_) % RX_SIZE; }

  void resetRx() {
    head_ = 0;
    tail_ = 0;
    iacState_ = 0;
  }

  void push(uint8_t data) {
    int next = (head_ + 1) % RX_SIZE;
    if (next == tail_) return;  // buffer full, drop the byte
    rx_[head_] = data;
    head_ = next;
  }

  /// Moves the incoming bytes to the internal buffer, removing the
  /// TELNET IAC sequences (they are terminal control, not user input).
  void pump() {
    while (client.available() && count() < RX_SIZE - 1) {
      int data = client.read();
      if (data < 0) break;
      if (iacState_ == 0) {
        if (data == 255) {
          iacState_ = 1;
        } else {
          push((uint8_t)data);
        }
      } else if (iacState_ == 1) {
        if (data == 255) {  // escaped 0xFF
          push(255);
          iacState_ = 0;
        } else if (data >= 251 && data <= 254) {
          iacState_ = 2;  // WILL/WONT/DO/DONT have an option byte
        } else {
          iacState_ = 0;
        }
      } else {
        iacState_ = 0;  // option byte consumed
      }
    }
  }
};

#endif  // DISABLE_CLI_TELNET

#endif  // TELNET_STREAM_H
