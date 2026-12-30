// Local fallback for browsers whose embedded viewers cannot load file: URLs.
import {createServer} from 'node:http';
import {readFile} from 'node:fs/promises';
const host='127.0.0.1', port=53240;
const page=new URL('../index.html',import.meta.url);
const server=createServer(async(req,res)=>{
  if(req.headers.host!==host+':'+port || !['GET','HEAD'].includes(req.method) ||
     !['/','/web/preview.html'].includes(req.url)){
    res.writeHead(404).end();return;
  }
  try{
    const bytes=await readFile(page);
    res.writeHead(200,{'Content-Type':'text/html; charset=utf-8','Cache-Control':'no-store',
      'X-Content-Type-Options':'nosniff','X-Frame-Options':'DENY'});
    res.end(bytes);
  }catch{res.writeHead(503).end('Rebuild the preview first.')}
});
server.listen(port,host,()=>console.log('http://'+host+':'+port+'/'));
