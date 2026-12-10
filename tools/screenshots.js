// FCP SATH - schermate dell'interfaccia per sito, Factory e annunci (IT ed EN), con segnale finto.
// Uso (dal Terminale): <Electron> tools/screenshots.js <cartella di uscita>
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
const { app, BrowserWindow } = require('electron');
const path = require('path'), fs = require('fs');
const out = path.resolve(process.argv[process.argv.length - 1]);
const LANGS = (process.env.SATH_LANGS || 'en').split(',');  // una lingua per avvio: SATH_LANGS=it
// SATH_SHOTS=main,stereo,wave,sono,io,presets,email,about,help,small (predefinito main): una schermata per voce
const SHOTS = (process.env.SATH_SHOTS || 'main').split(',');
const STATE = {
  main: '',
  stereo: "SCOPE.setView('stereo');",
  wave: "SCOPE.setView('wave');",
  sono: "SCOPE.setView('sono');",
  io: "H._emit({type:'layout', key:'5.1', channels:6, inOrder:'film', outOrder:'smpte'}); document.getElementById('ioBtn').click();",
  presets: "document.getElementById('presetName').click();",
  email: "showEmailGate({cancelable:true});",
  about: "showAbout();",
  help: "showHelp('drive'); document.querySelectorAll('.knob')[4]?.classList.add('hover');",
  small: "UI.scope=false; applyScopeUi();",
};
const ui = 'file://' + path.join(__dirname, '..', 'ui', 'index.html');
const wait = ms => new Promise(r => setTimeout(r, ms));
const anim = `(async () => {
  const P = { drive: 15, style: 0, focus: 230, width: 1.2, harmonics: 1800, mix: 35, lowCut: 110 };
  for (const k in P) setParam(k, P[k], false);
  document.getElementById('presetName').textContent = 'GEDEM body';
  await new Promise(r => setTimeout(r, 2500));   // misure finte dell'interfaccia (fakeMeters + demoAudio)
})()`;
app.whenReady().then(async () => {
  fs.mkdirSync(out, { recursive: true });
  for (const lang of LANGS) {
    const w = new BrowserWindow({ width: 1116, height: 661, useContentSize: true, show: false, backgroundColor: '#141414', webPreferences: { offscreen: false } });
    await w.loadURL(ui);
    await w.webContents.executeJavaScript(`localStorage.setItem('sath.email','demo@example.com'); localStorage.setItem('sath.lang','${lang}'); sessionStorage.setItem('sath.nag','1'); localStorage.setItem('sath.ui', JSON.stringify({scope:true, scopeView:'spectro', scopeSrc:'out'}));`);
    await new Promise(r => { w.webContents.once('did-finish-load', r); w.webContents.reload(); });
    await wait(800);
    await w.webContents.executeJavaScript(anim);
    await wait(3600);
    for (const sh of SHOTS) {
      w.setContentSize(1116, sh === 'small' ? 438 : 661); await wait(300);
      if (STATE[sh]) { await w.webContents.executeJavaScript(STATE[sh] + ' void 0'); await w.webContents.executeJavaScript(anim); await wait(sh === 'main' ? 0 : 3300); }
      const img = await w.webContents.capturePage();
      fs.writeFileSync(path.join(out, sh === 'main' ? `sath-window-${lang}.jpg` : `sath-${sh}-${lang}.jpg`), img.toJPEG(88));
      await w.webContents.executeJavaScript("closeMenus && closeMenus(); document.querySelectorAll('.ovl').forEach(o => o.remove()); SCOPE.setView('spectro'); UI.scope=true; applyScopeUi(); void 0");
    }
    await w.webContents.executeJavaScript(`localStorage.clear(); sessionStorage.clear();`);
    w.destroy();
  }
  app.quit();
});
