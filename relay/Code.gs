// Personal web app. Enable the advanced Gmail service with read-only scope.
function doGet(e){
  const props=PropertiesService.getScriptProperties();
  const token=props.getProperty("KEY");
  function reply(data){return ContentService.createTextOutput(JSON.stringify(data)).setMimeType(ContentService.MimeType.JSON);}
  if(!token||token.length<32||!e||!e.parameter||e.parameter.key!==token)return reply({error:"unauthorized"});
  const now=Math.floor(Date.now()/1000),rows=[];
  for(const [source,label,key] of [[1,"SC-MasViento","MAS_FROM"],[2,"SC-iKitesurf","IKITE_FROM"],[1,"SC-View","VIEW_FROM"]]){
    const sender=(props.getProperty(key)||"").trim().toLowerCase();
    if(!/^[a-z0-9_.+-]+@[a-z0-9.-]+$/.test(sender))continue;
    const found=Gmail.Users.Messages.list("me",{q:"label:"+label+" from:"+sender+" newer_than:1d",maxResults:12});
    for(const m of found.messages||[]){
      const msg=Gmail.Users.Messages.get("me",m.id,{format:"full"});
      function header(k){return (msg.payload.headers.find(h=>h.name.toLowerCase()===k)||{}).value||"";}
      if(header("from").replace(/^.*<([^>]+)>.*$/,"$1").trim().toLowerCase()!==sender)continue;
      function plain(p){
        if(p.mimeType==="text/plain"&&!p.filename&&p.body.data)return Utilities.newBlob(Utilities.base64DecodeWebSafe(p.body.data)).getDataAsString();
        return (p.parts||[]).map(plain).join("\n");
      }
      const body=plain(msg.payload);
      if(!body.trim())continue;
      const record=emailRow(source,key==="VIEW_FROM"?ventanaSection(body):header("subject")+"\n"+body,Math.floor(Number(msg.internalDate)/1000),now);
      if(record)rows.push(record);
    }
  }
  return reply({rows});
}
