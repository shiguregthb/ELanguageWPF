const http = require('http');
const crypto = require('crypto');

const server = http.createServer((req, res) => { res.end('ws test'); });
server.on('upgrade', (req, socket) => {
  const key = req.headers['sec-websocket-key'];
  const accept = crypto.createHash('sha1').update(key + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64');
  socket.write('HTTP/1.1 101 Switching Protocols\r\n' +
    'Upgrade: websocket\r\nConnection: Upgrade\r\n' +
    'Sec-WebSocket-Accept: ' + accept + '\r\n\r\n');

  // send server -> client text frame "ABC"
  const sendText = (s) => {
    const b = Buffer.from(s, 'utf8');
    socket.write(Buffer.concat([Buffer.from([0x81, b.length]), b]));
  };
  setTimeout(() => sendText('ABC'), 300);

  let buf = Buffer.alloc(0);
  socket.on('data', d => {
    buf = Buffer.concat([buf, d]);
    while (buf.length >= 2) {
      const b0 = buf[0], b1 = buf[1];
      let len = b1 & 0x7f, off = 2;
      if (len === 126) { if (buf.length < 4) return; len = buf.readUInt16BE(2); off = 4; }
      else if (len === 127) { if (buf.length < 10) return; len = Number(buf.readBigUInt64BE(2)); off = 10; }
      const masked = (b1 & 0x80) !== 0;
      const maskOff = off;
      if (masked) off += 4;
      if (buf.length < off + len) return;
      let payload = buf.slice(off, off + len);
      if (masked) {
        const mask = buf.slice(maskOff, maskOff + 4);
        payload = Buffer.from(payload.map((v, i) => v ^ mask[i % 4]));
      }
      const op = b0 & 0x0f;
      console.log('client frame op=' + op + ' len=' + payload.length + ' data=' + payload.toString('utf8'));
      buf = buf.slice(off + len);
    }
  });
  socket.on('close', () => console.log('closed'));
});
server.listen(19090, '127.0.0.1', () => console.log('ws test server 19090'));
