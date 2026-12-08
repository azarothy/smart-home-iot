// Publica cenários no broker como o ESP32 faria. Uso: node scenario_alerts.js <porta> <user> <pass> <base>
const mqtt = require(process.env.NM + '/mqtt');
const [port, user, pass, base] = process.argv.slice(2);
const dev = 'esp32-sala-01', room = 'sala';
const T = `${base}/${room}/${dev}/telemetry`, S = `${base}/${room}/${dev}/status`;
const c = mqtt.connect('mqtt://127.0.0.1:' + port, { username: user, password: pass });
const sleep = ms => new Promise(r => setTimeout(r, ms));
const tel = (o) => c.publish(T, JSON.stringify(Object.assign({ v: 1, temp: 24.0, umid: 55.0, luz: 60, presenca: 1, porta: 0, rssi: -60, uptime: 10 }, o)));
const marca = (t) => console.log('FASE', t, Date.now());
async function rep(o, n, ms = 1000) { for (let i = 0; i < n; i++) { tel(o); await sleep(ms); } }
c.on('connect', async () => {
  c.publish(S, 'online', { retain: true, qos: 1 });
  marca('0 status online, telemetria so 3 s depois (regressao da corrida de inicializacao)'); await sleep(3000);
  marca('1 normal');                 await rep({}, 4);
  marca('2 temperatura alta');       await rep({ temp: 31.5 }, 5);
  marca('3 histerese 29.5');         await rep({ temp: 29.5 }, 2);
  marca('3b normaliza 28');          await rep({ temp: 28.0 }, 2);
  marca('4 porta aberta sem presenca'); await rep({ porta: 1, presenca: 0 }, 5);
  marca('4b presenca volta');        await rep({ porta: 1, presenca: 1 }, 5);
  marca('4c porta fecha');           await rep({ porta: 0, presenca: 1 }, 2);
  marca('5 DHT null');               await rep({ temp: null, umid: null }, 4);
  marca('5b DHT volta');             await rep({}, 2);
  marca('9 variacao brusca');        await rep({ temp: 20 }, 1); await rep({ temp: 27.5 }, 2); await rep({ temp: 24 }, 1);
  marca('8 mensagens invalidas');
  c.publish(T, 'isto nao e json'); c.publish(T, '[1,2,3]'); c.publish(T, JSON.stringify({ v: 1, temp: 500, umid: -3, luz: 'x', presenca: 7, porta: 1.5 }));
  await sleep(1500); await rep({}, 1);
  marca('6 sem telemetria 10,5s (offline por timeout)'); await sleep(10500);
  marca('6b volta a transmitir');    await rep({}, 3);
  marca('7 LWT offline');            c.publish(S, 'offline', { retain: true, qos: 1 }); await sleep(2000);
  marca('7b volta online');          c.publish(S, 'online', { retain: true, qos: 1 }); await rep({}, 3);
  marca('fim'); c.end();
});
