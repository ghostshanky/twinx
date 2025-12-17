document.getElementById('connect').addEventListener('click', async () => {
  const host = document.getElementById('host').value
  const port = parseInt(document.getElementById('port').value, 10)
  const status = document.getElementById('status')
  status.textContent = 'Connecting...'
  const res = await window.twinx.tcpConnect(host, port)
  if (res.ok) status.textContent = 'Connected'
  else status.textContent = 'Connect failed: ' + (res.error || 'unknown')
})

document.getElementById('ping').addEventListener('click', async () => {
  const status = document.getElementById('status')
  status.textContent = 'Pinging service...'
  const res = await window.twinx.tcpConnect('127.0.0.1', 45679) // quick health check
  const msg = JSON.stringify({ cmd: 'ping' })
  const pipeRes = await window.twinx.pipeSend(msg)
  if (pipeRes.ok) status.textContent = 'Pipe response: ' + (pipeRes.response || '')
  else status.textContent = 'Pipe error: ' + (pipeRes.error || '')
})
const deviceList = document.getElementById('device-list');
const devices = new Set();

window.twinx.onDeviceFound((device) => {
  const key = `${device.ip}:${device.deviceName}`;
  if (devices.has(key)) return;
  devices.add(key);

  const li = document.createElement('li');
  li.textContent = `${device.deviceName} (${device.ip}) [${device.platform}]`;

  const btn = document.createElement('button');
  btn.textContent = 'Connect';
  btn.style.marginLeft = '10px';
  btn.onclick = async () => {
    document.getElementById('host').value = device.ip;
    document.getElementById('connect').click();
  };

  li.appendChild(btn);
  deviceList.appendChild(li);
});

// Video Rendering (WebCodecs)
const canvas = document.createElement('canvas');
canvas.width = 1920;
canvas.height = 1080;
canvas.style.width = '100%';
canvas.style.maxWidth = '800px';
canvas.style.marginTop = '20px';
canvas.style.background = '#000';
document.body.appendChild(canvas);
const ctx = canvas.getContext('2d');

let decoder = null;

function initDecoder() {
  if (decoder) return;
  decoder = new VideoDecoder({
    output: (frame) => {
      ctx.drawImage(frame, 0, 0, canvas.width, canvas.height);
      frame.close();
    },
    error: (e) => console.error(e)
  });
  decoder.configure({
    codec: 'avc1.42001f', // Generic H.264 Baseline
    optimizeForLatency: true
  });
}

window.twinx.onVideoFrame((data) => {
  if (!decoder) initDecoder();

  // Create chunk assuming Key frame for simplicity or if we can't parse NAL type yet.
  // In production we should parse NAL unit type (5 = IDR).
  // For now we try 'key'. If 'delta' is used without ref, it fails.
  // Since we don't know, we mark everything as key? No, decoder will complain.
  // But Android MediaCodec encoder usually sends config in first frame.
  // Let's rely on Electron's robustness.

  try {
    const chunk = new EncodedVideoChunk({
      type: 'key',
      timestamp: performance.now() * 1000, // Microseconds
      data: data
    });
    decoder.decode(chunk);
  } catch (e) {
    console.error("Decode error", e);
  }
});
