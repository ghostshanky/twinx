const { app, BrowserWindow, ipcMain } = require('electron')
const path = require('path')
const net = require('net')
const dgram = require('dgram')

let mainWindow

function createWindow() {
  mainWindow = new BrowserWindow({
    width: 900,
    height: 700,
    webPreferences: {
      preload: path.join(__dirname, 'preload.js'),
      nodeIntegration: true,
      contextIsolation: true
    }
  })
  mainWindow.loadFile('index.html')
}

app.whenReady().then(() => {
  createWindow()

  app.on('activate', function () {
    if (BrowserWindow.getAllWindows().length === 0) createWindow()
  })
})

app.on('window-all-closed', function () {
  if (process.platform !== 'darwin') app.quit()
})

// UDP Discovery (Listen for Android devices)
const udpSocket = dgram.createSocket('udp4')
udpSocket.on('message', (msg, rinfo) => {
  try {
    const data = JSON.parse(msg.toString())
    if (mainWindow && data.type === 'DISCOVER') {
      mainWindow.webContents.send('device-found', { ...data, ip: rinfo.address })
    }
  } catch (e) { }
})
udpSocket.bind(45678, () => {
  udpSocket.setBroadcast(true)
})

// TCP Connect (Proxy)
ipcMain.handle('tcp-connect', async (event, host, port) => {
  return new Promise((resolve, reject) => {
    const sock = new net.Socket()
    sock.setNoDelay(true)
    sock.connect(port, host, () => {
      sock.end() // Just checking connection for now
      resolve({ ok: true })
    })
    sock.on('error', (err) => {
      resolve({ ok: false, error: err.message })
    })
  })
})

// Persistent IPC Pipe
let ipcClient = null;

function connectIpc() {
  if (ipcClient) return;
  const pipePath = '\\\\.\\pipe\\TwinxIPC';
  ipcClient = net.connect(pipePath, () => {
    console.log('Connected to Service Pipe');
  });

  let buffer = Buffer.alloc(0);

  ipcClient.on('data', (data) => {
    buffer = Buffer.concat([buffer, data]);

    while (buffer.length >= 6) {
      // Header: Type(2) + Len(4)
      const type = buffer.readUInt16LE(0);
      const len = buffer.readUInt32LE(2);

      if (buffer.length >= 6 + len) {
        const payload = buffer.slice(6, 6 + len);

        if (type === 5) { // STREAM_FRAME
          if (mainWindow) mainWindow.webContents.send('video-frame', payload);
        }

        buffer = buffer.slice(6 + len);
      } else {
        break; // Wait for more data
      }
    }
  });

  ipcClient.on('error', (err) => {
    console.log('Pipe error, retrying...', err.message);
    ipcClient = null;
    setTimeout(connectIpc, 2000); // Retry loop
  });

  ipcClient.on('close', () => {
    ipcClient = null;
    setTimeout(connectIpc, 2000);
  });
}

// Start IPC connection loop
connectIpc();

// Send command to Service via Pipe
ipcMain.handle('pipe-send', async (event, message) => {
  if (!ipcClient) return { ok: false, error: 'Not connected to service' };
  ipcClient.write(message + '\n');
  return { ok: true };
});
