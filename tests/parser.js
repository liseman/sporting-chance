const fs=require('fs'),assert=require('assert');
eval(fs.readFileSync("relay/Parser.gs","utf8"));
assert.deepEqual(parseWind("15–21 kt; gusts 28 knots"),[18]);
assert.deepEqual(parseWind("20 mph"),[17.4]);
assert.deepEqual(parseWind("10 m/s"),[19.4]);
const t=1798490000, day=Math.floor((t-25200)/86400);
assert.equal(emailRow(1,"La Ventana hoy 12 a 18 nudos",t,t).knots,15);
assert.equal(emailRow(2,"El Sargento forecast tomorrow 20 mph",t,t).day,day+1);
for(const s of ["observed 19 kn","today 6 kn and 16 knots","today threshold 15 kt","today 10 kt tomorrow 20 kt","16 knots"])
assert(!emailRow(2,"La Ventana forecast "+s,t,t));
assert(!emailRow(1,"La Ventana today 20 kt",t,t+86400));
assert(!emailRow(2,"Los Angeles forecast today 17 kt",t,t));
console.log('Parser tests passed');
assert.equal(ventanaSection("News\n\nMas Viento: Hurricane update La Ventana today 100 mph"),"");
const section=ventanaSection("Sale 99 mph\n\nMás Viento Nerd Note - La Ventana today 16-20 kt\n\nRide 30 mph");
assert.equal(emailRow(1,section,t,t).knots,18);
assert(!ventanaSection("Mas Viento Nerd Note - background winds La Ventana today 8 kt"));
