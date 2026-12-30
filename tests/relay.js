const fs=require("fs"),vm=require("vm"),assert=require("assert");
const key="B".repeat(64);
let reads=0;
const data={
 PropertiesService:{getScriptProperties:()=>({getProperty:p=>p==="KEY"?key:"example@example.org"})},
 ContentService:{MimeType:{JSON:1},createTextOutput:s=>({setMimeType:()=>JSON.parse(s)})},
 Gmail:{Users:{Messages:{list:(me,{q})=>{reads++;return {messages:[{id:q.split(" ")[0]}]}},
 get:(me,id)=>({internalDate:Date.now(),payload:{headers:[{name:"From",value:"Example <example@example.org>"}],mimeType:"text/plain",body:{data:id}}})}}},
 Utilities:{base64DecodeWebSafe:id=>id,newBlob:id=>({getDataAsString:()=>({"label:SC-View":"News\n\nMas Viento Nerd Note - La Ventana today 15-19 kt\n\nStore sale","label:SC-MasViento":"La Ventana winds aloft","label:SC-iKitesurf":"Forecast La Ventana tomorrow 11 kt"})[id]})}
};
vm.runInNewContext(["Parser","Code"].map(f=>fs.readFileSync("relay/"+f+".gs","utf8")).join("\n"),data);
assert(data.doGet({parameter:{key:"wrong"}}).error);assert.equal(reads,0);
const r=data.doGet({parameter:{key}});assert.deepEqual(r.rows.map(v=>[v.source,v.knots]),[[2,11],[1,17]]);
console.log("Simulated mailbox and authorization passed");
