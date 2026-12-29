// Probă pe dispozitivul deja instalat. Trimite exclusiv o adresă IPv4 invalidă.
// Node 20: node --experimental-websocket tests/test_lan_browser.js <IP-ul ceasului sau ceas.local>
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const { spawn } = require("node:child_process");

const host = process.argv[2] || "ceas.local";
const octets = host.split(".").map(Number);
const privateIp = /^(?:[0-9]{1,3}\.){3}[0-9]{1,3}$/.test(host) &&
    octets.every(n => n <= 255) &&
    (octets[0] === 10 || (octets[0] === 172 && octets[1] >= 16 && octets[1] <= 31) ||
     (octets[0] === 192 && octets[1] === 168));
if (!privateIp && !/^[a-z0-9-]+\.local$/.test(host))
    throw new Error("Indica adresa locala a ceasului.");
const root = "http://" + host;
const chrome = "C:/Program Files/Google/Chrome/Application/chrome.exe";
const pause = ms => new Promise(resolve => setTimeout(resolve, ms));

async function main() {
    const profile = fs.mkdtempSync(path.join(os.tmpdir(), "ceas-browser-"));
    const browser = spawn(chrome, [
        "--headless=new", "--disable-gpu", "--no-first-run",
        "--disable-background-networking", "--disable-sync", "--disable-component-update",
        "--no-proxy-server", "--remote-debugging-port=0", "--user-data-dir=" + profile,
        "about:blank"
    ], { windowsHide: true, stdio: "ignore" });
    let socket;
    try {
        const debugFile = path.join(profile, "DevToolsActivePort");
        for (let i = 0; i < 80 && !fs.existsSync(debugFile); ++i) await pause(100);
        const port = fs.readFileSync(debugFile, "utf8").split("\n")[0];
        const targets = await (await fetch("http://127.0.0.1:" + port + "/json/list")).json();
        const target = targets.find(t => t.type === "page");
        socket = new WebSocket(target.webSocketDebuggerUrl);
        await new Promise((resolve, reject) => {
            socket.addEventListener("open", resolve, { once: true });
            socket.addEventListener("error", reject, { once: true });
        });
        let next = 0;
        const pending = new Map(), requests = new Set();
        socket.addEventListener("message", event => {
            const m = JSON.parse(event.data);
            if (m.id && pending.has(m.id)) {
                const resolve = pending.get(m.id);
                pending.delete(m.id);
                resolve(m.result);
            }
            if (m.method === "Network.requestWillBeSent" && m.params.request.url.startsWith(root))
                requests.add(m.params.requestId);
            if (m.method === "Network.responseReceived" && requests.has(m.params.requestId))
                console.log("HTTP", m.params.response.status, new URL(m.params.response.url).pathname);
            if (m.method === "Network.loadingFailed" && requests.has(m.params.requestId))
                console.log("Eroare browser:", m.params.errorText);
        });
        function call(method, params = {}) {
            return new Promise(resolve => {
                const id = ++next;
                pending.set(id, resolve);
                socket.send(JSON.stringify({ id, method, params }));
            });
        }
        async function evaluate(expression) {
            const r = await call("Runtime.evaluate", { expression, returnByValue: true });
            return r.result.value;
        }
        await call("Network.enable");
        await call("Page.enable");
        await call("Page.navigate", { url: root });
        for (let i = 0; i < 60; ++i) {
            if (await evaluate("!!document.getElementById('save') && !document.getElementById('save').disabled"))
                break;
            await pause(100);
        }
        if (!(await evaluate("!!document.getElementById('save') && !document.getElementById('save').disabled")))
            throw new Error("Pagina nu a incarcat configuratia.");
        await evaluate(`document.getElementById('mode').value='static';
            document.getElementById('mode').dispatchEvent(new Event('change'));
            document.getElementById('ip').value='192.168.0.256';
            document.getElementById('save').click(); true`);
        let message = "";
        for (let i = 0; i < 60 && !message; ++i) {
            message = await evaluate("document.getElementById('msg').textContent");
            await pause(100);
        }
        console.log("Mesaj pagina:", message);
        if (!message.includes("Setarile se pastreaza") && !message.includes("invalida"))
            process.exitCode = 1;
    } finally {
        if (socket) socket.close();
        browser.kill();
        await pause(1000);
        // Eliminăm exclusiv profilul temporar creat de această probă.
        const resolved = fs.realpathSync(profile);
        const parent = fs.realpathSync(os.tmpdir());
        if (path.dirname(resolved).toLowerCase() === parent.toLowerCase() &&
            path.basename(resolved).startsWith("ceas-browser-")) {
            try { fs.rmSync(resolved, { recursive: true, force: true }); }
            catch { console.log("Profil temporar ramas in directorul temporar."); }
        }
    }
}

main().catch(error => {
    console.error(error.message);
    process.exitCode = 1;
});
