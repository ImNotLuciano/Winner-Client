const { contextBridge, ipcRenderer } = require('electron');

contextBridge.exposeInMainWorld('winnerLauncher', {
  launch: () => ipcRenderer.invoke('winner:launch'),
  getAppInfo: () => ipcRenderer.invoke('winner:app-info'),
  onStatus: (callback) => {
    const listener = (_event, status) => callback(status);
    ipcRenderer.on('winner:launch-status', listener);
    return () => ipcRenderer.removeListener('winner:launch-status', listener);
  }
});
