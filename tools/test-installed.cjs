const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const source = fs.readFileSync('Manager/library.js','utf8');
const nodes = {};
function element(tag,textContent){
  return {tag,textContent,children:[],value:'',append(...parts){this.children.push(...parts)},
    replaceChildren(...parts){this.children=parts},setAttribute(){},getAttribute(key){return this[key]},addEventListener(key,fn){this[key]=fn},
    after(node){nodes[node.id]=node}};
}
const requests=[];
let pin,confirmed=true,folder=1;
const context = {element,managerTabs:[element()],selectTab(){},$:()=>element(),
  state:{manager:true},window:{confirm:()=>confirmed,prompt:()=>pin},
  action:(label,click)=>({label,click}),
  async saveJSON(path,post){
    requests.push(path);
    if(path==='/api/installed')return {items:[{name:'Test title',id:'TEST00001'}]};
    assert.equal(post,true);
    if(path.includes('/code?'))return {sent:true};
    assert.equal(path,'/api/installed/remove?id=TEST00001&code=012345');
    return {code:0,folder};
  }};
vm.runInNewContext(source.slice(source.indexOf('function fillSaveGameHeading('),source.indexOf('function saveGameHeading('))+
  source.slice(source.indexOf('function installedControls()'),source.indexOf('  saveManagerControls(); backgroundControls();'))+'installedControls();',context);
(async()=>{
  const [, ,row,status,list]=nodes['panel-installed'].children[0].children;
  await row.children[1].click();
  const [icon,label]=list.children[0].children[0].children;
  assert.equal(label.children[0].textContent,'Test title');
  const image=icon.children[0];
  assert.equal(image.src,'/api/installed/icon?title=TEST00001');
  assert.equal(image.loading,'lazy');
  image.error();assert.equal(image.hidden,true);assert.equal(icon.textContent,'TEST');
  context.repositoryBase='/';
  context.state.catalog={games:{PPSA12345:{cover:'Manager/covers/PPSA12345.jpg'}}};
  const heading=element('summary');
  context.fillSaveGameHeading(heading,'PPSA12345','PPSA12345',{},true);
  const game=heading.children[0].children[0];
  game.error();assert.equal(game.src,'/Manager/covers/PPSA12345.jpg');
  game.error();assert.equal(game.hidden,true);
  const search=row.children[0];
  search.value='none';search.input();assert.equal(list.children[0].tag,'p');
  search.value='test00001';search.input();
  const remove=()=>list.children[0].children.at(-1).click();
  confirmed=false;await remove();assert.equal(requests.length,1);
  confirmed=true;
  for(pin of [null,'123','12345x'])await remove();
  assert.ok(!requests.some(path=>path.includes('/remove')));
  pin='012345';await remove();assert.match(status.textContent,/unverified/);
  folder=0;await remove();assert.match(status.textContent,/folder removed/);
  const review=()=>list.children[0].children.at(-2).click();
  const original=context.saveJSON;
  const job={status:0,job_id:12,operation:'delete',title_id:'TEST00001',active:true};
  let deletes=0,finishedId=12;
  context.setTimeout=resolve=>resolve();
  context.window.prompt=message=>{assert.match(message,/\/data\/homebrew\/Test/);return pin};
  context.saveJSON=async(path,post)=>{
    if(!path.includes('/source-'))return original(path,post);
    assert.equal(post,true);
    if(path.endsWith('/source-code?id=TEST00001'))return {path:'/data/homebrew/Test'};
    if(path.endsWith('/source-status?id=TEST00001'))return {...job,active:false,state:'completed',job_id:finishedId};
    assert.equal(path,'/api/installed/source-delete?id=TEST00001&code=012345');
    deletes++;return job;
  };
  pin=null;await review();assert.equal(deletes,0);
  pin='012345';await review();assert.equal(deletes,1);assert.match(status.textContent,/deleted \/data\/homebrew\/Test/);
  finishedId=13;await review();assert.match(status.textContent,/unverified/);
  console.log('Installed title UI checks passed');
})().catch(error=>{console.error(error);process.exitCode=1});
