// WsClient.h - a small WebSocket client over TLS for the Mystic Pickle.
// Copy this file unchanged into any sketch that talks to Gemini Live.
//
// Why not a library: the common Arduino WebSocket library drops the close
// reason the server sends, and that reason is the only explanation Gemini gives
// for a bad model ID or request. This client keeps it.
//
//   WsClient ws;
//   if (!ws.connect("example.com", "/path")) Serial.println(ws.error());
//   ws.sendText("{...}");
//   while (ws.poll()) handle(ws.message(), ws.messageLength());
//   if (!ws.connected()) Serial.printf("closed %u %s\n", ws.closeCode(), ws.closeReason());
//
// The server is checked against the core's built-in Mozilla CA bundle.
// Messages are collected in PSRAM when there is some. poll() never blocks while
// nothing has arrived, but once a frame starts it reads the whole frame.

#pragma once
#include <Arduino.h>
#include <NetworkClientSecure.h>
#include <esp_heap_caps.h>
#include <esp_random.h>

class WsClient {
 public:
  static const size_t kMaxMessage = 256 * 1024;  // larger messages are skipped and counted

  ~WsClient() { heap_caps_free(buf_); }

  // Opens TLS to host:443 and upgrades to a WebSocket. On failure, error() says why.
  // The path may hold secrets (an API key): it is never printed.
  bool connect(const char *host, const char *path, uint32_t timeoutMs = 15000) {
    stop();
    error_ = "";
    closeCode_ = 0;
    closeReason_[0] = '\0';

    tls_.useBuiltinCACertBundle();
    if (!tls_.connect(host, 443, timeoutMs)) {
      char why[100] = "";
      tls_.lastError(why, sizeof(why));
      error_ = String("TLS connection failed: ") + why;
      return false;
    }

    uint8_t nonce[16];
    esp_fill_random(nonce, sizeof(nonce));
    char key[25];
    base64(nonce, sizeof(nonce), key);
    String request = String("GET ") + path + " HTTP/1.1\r\nHost: " + host +
                     "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: " + key +
                     "\r\nSec-WebSocket-Version: 13\r\n\r\n";
    if (!writeAll((const uint8_t *)request.c_str(), request.length())) {
      error_ = "Sending the handshake failed";
      tls_.stop();
      return false;
    }

    String status;
    if (!readLine(status, timeoutMs)) {
      error_ = "No reply to the handshake";
      tls_.stop();
      return false;
    }
    if (status.indexOf(" 101") < 0) {
      // Not upgraded: keep the status line and the start of the body to explain why.
      error_ = "Handshake refused: " + status;
      String line;
      while (readLine(line, 2000) && line.length()) {}  // skip headers
      uint8_t body[300];
      size_t n = readSome(body, sizeof(body) - 1, 2000);
      body[n] = '\0';
      if (n) error_ += String("\n") + (const char *)body;
      tls_.stop();
      return false;
    }
    String line;
    while (true) {  // skip the rest of the headers up to the blank line
      if (!readLine(line, timeoutMs)) {
        error_ = "Handshake headers cut off";
        tls_.stop();
        return false;
      }
      if (line.length() == 0) break;
    }
    connected_ = true;
    return true;
  }

  bool connected() const { return connected_; }

  bool sendText(const char *text, size_t len) { return sendFrame(0x1, (const uint8_t *)text, len); }
  bool sendText(const String &text) { return sendText(text.c_str(), text.length()); }

  // Reads what has arrived. Returns true when a whole message is ready in
  // message() / messageLength(). Call it again until it returns false.
  bool poll() {
    ready_ = false;
    while (connected_ && !ready_) {
      if (tls_.available() <= 0) {
        if (!tls_.connected()) lost("connection lost");
        break;
      }
      readFrame();
    }
    return ready_;
  }

  // The latest message, null-terminated. Text and binary frames are both
  // collected here (Gemini may send its JSON in either).
  const char *message() const { return buf_; }
  size_t messageLength() const { return msgLen_; }

  // Sends a close frame and drops the connection.
  void close(uint16_t code = 1000) {
    if (connected_) {
      uint8_t payload[2] = {(uint8_t)(code >> 8), (uint8_t)code};
      sendFrame(0x8, payload, 2);
    }
    stop();
  }

  // Why the connection ended: the server's close code and reason, or 1006 if it just dropped.
  uint16_t closeCode() const { return closeCode_; }
  const char *closeReason() const { return closeReason_; }
  const String &error() const { return error_; }
  uint32_t skippedMessages() const { return skipped_; }  // messages over kMaxMessage

 private:
  NetworkClientSecure tls_;
  bool connected_ = false, ready_ = false, overflow_ = false;
  char *buf_ = nullptr;
  size_t cap_ = 0, msgLen_ = 0;
  uint16_t closeCode_ = 0;
  char closeReason_[124] = "";
  String error_;
  uint32_t skipped_ = 0;

  void stop() {
    tls_.stop();
    connected_ = false;
  }

  void lost(const char *why) {
    if (closeCode_ == 0) {
      closeCode_ = 1006;
      strlcpy(closeReason_, why, sizeof(closeReason_));
    }
    stop();
  }

  void readFrame() {
    uint8_t h[2];
    if (!readExact(h, 2)) return lost("timed out reading a frame");
    bool fin = h[0] & 0x80;
    uint8_t op = h[0] & 0x0F;
    bool masked = h[1] & 0x80;
    uint64_t len = h[1] & 0x7F;
    if (len >= 126) {
      uint8_t ext[8];
      size_t n = len == 126 ? 2 : 8;
      if (!readExact(ext, n)) return lost("timed out reading a frame");
      len = 0;
      for (size_t i = 0; i < n; i++) len = (len << 8) | ext[i];
    }
    uint8_t mask[4] = {0, 0, 0, 0};
    if (masked && !readExact(mask, 4)) return lost("timed out reading a frame");

    if (op >= 0x8) {  // control frame: close, ping or pong, at most 125 bytes
      uint8_t p[125];
      if (len > sizeof(p) || !readExact(p, len)) return lost("bad control frame");
      for (size_t i = 0; i < len; i++) p[i] ^= mask[i & 3];
      if (op == 0x9) {
        sendFrame(0xA, p, len);  // answer ping with pong
      } else if (op == 0x8) {
        closeCode_ = len >= 2 ? (p[0] << 8) | p[1] : 1005;
        size_t r = len > 2 ? len - 2 : 0;
        if (r > sizeof(closeReason_) - 1) r = sizeof(closeReason_) - 1;
        memcpy(closeReason_, p + 2, r);
        closeReason_[r] = '\0';
        sendFrame(0x8, p, len >= 2 ? 2 : 0);  // confirm the close
        stop();
      }
      return;
    }

    if (op != 0x0) {  // text or binary: a new message starts
      msgLen_ = 0;
      overflow_ = false;
    }
    if (overflow_ || msgLen_ + len > kMaxMessage) {
      overflow_ = true;
      if (!skip(len)) return lost("timed out skipping a large message");
    } else {
      if (!reserve(msgLen_ + len + 1)) {
        overflow_ = true;
        if (!skip(len)) return lost("timed out skipping a message");
      } else {
        if (!readExact((uint8_t *)buf_ + msgLen_, len)) return lost("timed out reading a message");
        if (masked) {
          for (size_t i = 0; i < len; i++) buf_[msgLen_ + i] ^= mask[i & 3];
        }
        msgLen_ += len;
        buf_[msgLen_] = '\0';
      }
    }
    if (fin) {
      if (overflow_) {
        skipped_++;
        msgLen_ = 0;
      } else {
        ready_ = true;
      }
    }
  }

  bool sendFrame(uint8_t op, const uint8_t *data, size_t len) {
    if (!connected_) return false;
    uint8_t out[512];
    size_t n = 0;
    out[n++] = 0x80 | op;  // final frame
    if (len < 126) {
      out[n++] = 0x80 | len;  // client frames are always masked
    } else if (len < 65536) {
      out[n++] = 0x80 | 126;
      out[n++] = len >> 8;
      out[n++] = len;
    } else {
      out[n++] = 0x80 | 127;
      for (int i = 7; i >= 0; i--) out[n++] = (uint8_t)((uint64_t)len >> (8 * i));
    }
    uint8_t mask[4];
    esp_fill_random(mask, sizeof(mask));
    memcpy(out + n, mask, 4);
    n += 4;
    for (size_t i = 0; i < len; i++) {
      out[n++] = data[i] ^ mask[i & 3];
      if (n == sizeof(out)) {
        if (!writeAll(out, n)) return false;
        n = 0;
      }
    }
    return n == 0 || writeAll(out, n);
  }

  bool writeAll(const uint8_t *data, size_t len) {
    while (len) {
      size_t w = tls_.write(data, len);
      if (w == 0) {
        lost("write failed");
        return false;
      }
      data += w;
      len -= w;
    }
    return true;
  }

  // Waits for exactly n bytes. The timeout restarts whenever data arrives.
  bool readExact(uint8_t *dst, size_t n, uint32_t timeoutMs = 5000) {
    size_t got = 0;
    uint32_t last = millis();
    while (got < n) {
      int r = tls_.read(dst + got, n - got);
      if (r > 0) {
        got += r;
        last = millis();
      } else if (!tls_.connected() || millis() - last > timeoutMs) {
        return false;
      } else {
        delay(1);
      }
    }
    return true;
  }

  // Reads up to n bytes, stopping after a quiet timeoutMs.
  size_t readSome(uint8_t *dst, size_t n, uint32_t timeoutMs) {
    size_t got = 0;
    uint32_t last = millis();
    while (got < n && tls_.connected() && millis() - last < timeoutMs) {
      int r = tls_.read(dst + got, n - got);
      if (r > 0) {
        got += r;
        last = millis();
      } else {
        delay(1);
      }
    }
    return got;
  }

  bool skip(uint64_t len) {
    uint8_t scratch[256];
    while (len) {
      size_t n = len < sizeof(scratch) ? len : sizeof(scratch);
      if (!readExact(scratch, n)) return false;
      len -= n;
    }
    return true;
  }

  // One handshake line, without the CRLF.
  bool readLine(String &line, uint32_t timeoutMs) {
    line = "";
    uint8_t c;
    while (readExact(&c, 1, timeoutMs)) {
      if (c == '\n') return true;
      if (c != '\r') line += (char)c;
    }
    return false;
  }

  // Grows the message buffer, preferring PSRAM. It is kept between messages.
  bool reserve(size_t size) {
    if (size <= cap_) return true;
    size_t want = size < 4096 ? 4096 : size + size / 2;
    if (want > kMaxMessage + 1) want = kMaxMessage + 1;
    if (want < size) return false;
    char *p = (char *)heap_caps_realloc(buf_, want, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!p) p = (char *)heap_caps_realloc(buf_, want, MALLOC_CAP_8BIT);
    if (!p) return false;
    buf_ = p;
    cap_ = want;
    return true;
  }

  static void base64(const uint8_t *in, size_t len, char *out) {
    static const char abc[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t o = 0;
    for (size_t i = 0; i < len; i += 3) {
      uint32_t v = in[i] << 16;
      if (i + 1 < len) v |= in[i + 1] << 8;
      if (i + 2 < len) v |= in[i + 2];
      out[o++] = abc[(v >> 18) & 63];
      out[o++] = abc[(v >> 12) & 63];
      out[o++] = i + 1 < len ? abc[(v >> 6) & 63] : '=';
      out[o++] = i + 2 < len ? abc[v & 63] : '=';
    }
    out[o] = '\0';
  }
};
