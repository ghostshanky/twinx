const { contextBridge, ipcRenderer } = require('electron')

contextBridge.exposeInMainWorld('twinx', {
  tcpConnect: (host, port) => ipcRenderer.invoke('tcp-connect', host, port),
  pipeSend: (msg) => ipcRenderer.invoke('pipe-send', msg),
  onDeviceFound: (callback) => ipcRenderer.on('device-found', (event, data) => callback(data)),
  onVideoFrame: (callback) => ipcRenderer.on('video-frame', (event, data) => callback(data))
})
