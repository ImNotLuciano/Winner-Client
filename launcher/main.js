const { app, BrowserWindow, shell, ipcMain } = require('electron');
const path = require('node:path');
const fs = require('node:fs');
const https = require('node:https');
const { execFile, spawn } = require('node:child_process');

const DLL_URL =
  'https://github.com/ImNotLuciano/Winner-Client/releases/download/nightly/Winner.dll';
const MINECRAFT_PROCESS = 'Minecraft.Windows.exe';
const MINECRAFT_APP_ID = 'Microsoft.MinecraftUWP_8wekyb3d8bbwe!App';

let mainWindow = null;
let launching = false;

function createWindow() {
  mainWindow = new BrowserWindow({
    width: 1280,
    height: 820,
    minWidth: 980,
    minHeight: 640,
    backgroundColor: '#0a1620',
    title: 'Winner. Client',
    autoHideMenuBar: true,
    titleBarStyle: 'hidden',
    titleBarOverlay: { color: '#0a1620', symbolColor: '#d9f2ff', height: 36 },
    icon: path.join(__dirname, 'assets', 'winner-logo.png'),
    webPreferences: {
      preload: path.join(__dirname, 'preload.js'),
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: true
    }
  });
  mainWindow.loadFile(path.join(__dirname, 'index.html'));
  mainWindow.webContents.setWindowOpenHandler(({ url }) => {
    if (/^https?:\/\//.test(url)) shell.openExternal(url);
    return { action: 'deny' };
  });
  mainWindow.webContents.on('will-navigate', (event, url) => {
    if (!url.startsWith('file://')) {
      event.preventDefault();
      if (/^https?:\/\//.test(url)) shell.openExternal(url);
    }
  });
}

function status(stage, message) {
  if (mainWindow && !mainWindow.isDestroyed()) {
    mainWindow.webContents.send('winner:launch-status', { stage, message });
  }
}

function httpsRequest(url, method) {
  return new Promise((resolve, reject) => {
    const req = https.request(url, { method, headers: { 'User-Agent': 'Winner-Launcher' } }, (res) => {
      if ([301, 302, 303, 307, 308].includes(res.statusCode) && res.headers.location) {
        res.resume();
        resolve(httpsRequest(res.headers.location, method));
        return;
      }
      resolve(res);
    });
    req.on('error', reject);
    req.setTimeout(30000, () => req.destroy(new Error('Network timeout')));
    req.end();
  });
}

// Download the Winner. DLL from the Winner-Client nightly release, cached in
// userData. A HEAD request compares ETag/size so repeat launches are instant
// when nothing changed; if the network is down we fall back to the cache.
async function ensureDll() {
  const dir = path.join(app.getPath('userData'), 'dll');
  fs.mkdirSync(dir, { recursive: true });
  const dllPath = path.join(dir, 'Winner.dll');
  const metaPath = path.join(dir, 'Winner.dll.json');
  const cached = fs.existsSync(dllPath) && fs.statSync(dllPath).size > 0;
  let meta = {};
  try { meta = JSON.parse(fs.readFileSync(metaPath, 'utf8')); } catch { /* first run */ }

  let head = null;
  try { head = await httpsRequest(DLL_URL, 'HEAD'); head.resume(); } catch { /* offline */ }
  if (head && head.statusCode === 200) {
    const etag = head.headers.etag || '';
    const size = Number(head.headers['content-length'] || 0);
    if (cached && etag && meta.etag === etag) return dllPath;
    if (cached && !etag && size && fs.statSync(dllPath).size === size) return dllPath;

    status('downloading', 'Downloading the Winner. DLL…');
    const res = await httpsRequest(DLL_URL, 'GET');
    if (res.statusCode !== 200) {
      res.resume();
      if (cached) return dllPath;
      throw new Error(`DLL download failed (HTTP ${res.statusCode}). Check your connection and try again.`);
    }
    const tmp = dllPath + '.tmp';
    await new Promise((resolve, reject) => {
      const out = fs.createWriteStream(tmp);
      res.pipe(out);
      out.on('finish', resolve);
      out.on('error', reject);
      res.on('error', reject);
    });
    fs.renameSync(tmp, dllPath);
    fs.writeFileSync(metaPath, JSON.stringify({ etag: res.headers.etag || etag, url: DLL_URL }));
    return dllPath;
  }
  if (cached) return dllPath; // offline but we already have a DLL
  throw new Error('Could not download the Winner. DLL. Check your connection and try again.');
}

function findMinecraftPid() {
  return new Promise((resolve) => {
    execFile('tasklist', ['/FI', `IMAGENAME eq ${MINECRAFT_PROCESS}`, '/FO', 'CSV', '/NH'],
      { windowsHide: true }, (err, stdout) => {
        if (err) return resolve(null);
        for (const line of stdout.split(/\r?\n/)) {
          const m = line.match(/"Minecraft\.Windows\.exe","(\d+)"/i);
          if (m) return resolve(Number(m[1]));
        }
        resolve(null);
      });
  });
}

async function launchMinecraftAndWait() {
  let pid = await findMinecraftPid();
  if (pid) return pid;
  status('launching', 'Starting Minecraft…');
  // Primary: launch the installed UWP app. Fallback: minecraft:// protocol.
  await new Promise((resolve) => {
    const child = spawn('explorer.exe', [`shell:AppsFolder\\${MINECRAFT_APP_ID}`],
      { windowsHide: true, detached: true, stdio: 'ignore' });
    child.on('error', () => shell.openExternal('minecraft://').catch(() => {}));
    child.unref();
    resolve();
  });
  status('waiting', 'Waiting for Minecraft to load…');
  const deadline = Date.now() + 60000;
  while (Date.now() < deadline) {
    await new Promise((r) => setTimeout(r, 1500));
    pid = await findMinecraftPid();
    if (pid) return pid;
  }
  throw new Error('Minecraft did not start within 60 seconds. Is Minecraft for Windows installed?');
}

function injectorPath() {
  // Packaged: extraResources puts injector.exe next to the app resources.
  // Dev: build/injector.exe in the project folder.
  const packaged = path.join(process.resourcesPath || '', 'injector.exe');
  if (app.isPackaged && fs.existsSync(packaged)) return packaged;
  return path.join(__dirname, 'build', 'injector.exe');
}

function inject(pid, dllPath) {
  return new Promise((resolve, reject) => {
    const exe = injectorPath();
    if (!fs.existsSync(exe)) {
      return reject(new Error('Injector helper is missing from this install. Reinstall Winner. Client.'));
    }
    execFile(exe, [String(pid), dllPath], { windowsHide: true, timeout: 30000 },
      (err, stdout, stderr) => {
        const out = `${stdout || ''} ${stderr || ''}`.trim();
        if (err) {
          reject(new Error(
            `Could not load Winner. into Minecraft. ${out || 'Your antivirus may have blocked it — allow Winner. Client and try again.'}`));
        } else resolve(out);
      });
  });
}

async function launchFlow() {
  if (process.platform !== 'win32') {
    return { ok: false, message: 'Winner. Client runs on Windows (Minecraft for Windows 10/11).' };
  }
  if (launching) return { ok: false, message: 'Already launching…' };
  launching = true;
  try {
    status('downloading', 'Checking for the latest Winner. DLL…');
    const dllPath = await ensureDll();
    const pid = await launchMinecraftAndWait();
    // Give the game a moment to finish initialising before loading the DLL.
    status('waiting', 'Minecraft is up, giving it a moment…');
    await new Promise((r) => setTimeout(r, 4000));
    status('injecting', 'Loading Winner. into Minecraft…');
    await inject(pid, dllPath);
    status('done', 'Winner. is in game.');
    return { ok: true, message: 'Winner. is in game.' };
  } catch (err) {
    const message = err && err.message ? err.message : String(err);
    status('error', message);
    return { ok: false, message };
  } finally {
    launching = false;
  }
}

app.whenReady().then(() => {
  ipcMain.handle('winner:launch', launchFlow);
  ipcMain.handle('winner:app-info', () => ({
    name: 'Winner. Client',
    version: app.getVersion(),
    platform: process.platform
  }));
  createWindow();
  app.on('activate', () => {
    if (BrowserWindow.getAllWindows().length === 0) createWindow();
  });
});

app.on('window-all-closed', () => {
  if (process.platform !== 'darwin') app.quit();
});
