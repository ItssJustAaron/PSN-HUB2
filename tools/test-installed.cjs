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
const token='a'.repeat(32);
let confirmed=true,folder=1;
const context = {element,managerTabs:[element()],selectTab(){},$:()=>element(),
  state:{manager:true},window:{confirm:()=>confirmed},
  action:(label,click)=>({label,click}),
  async saveJSON(path,post){
    requests.push(path);
    if(path==='/api/installed')return {items:[{name:'Test title',id:'TEST00001'}]};
    assert.equal(post,true);
    if(path==='/api/installed/source-info?id=TEST00001')return {path:null,review:token};
    assert.equal(path,'/api/installed/remove?id=TEST00001&review='+token);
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
  confirmed=false;await remove();assert.equal(requests.length,2);
  confirmed=true;
  assert.ok(!requests.some(path=>path.includes('/remove')));
  await remove();assert.match(status.textContent,/unverified/);
  folder=0;await remove();assert.match(status.textContent,/folder removed/);
  const review=remove;
  const original=context.saveJSON;
  const job={status:0,job_id:12,operation:'delete',title_id:'TEST00001',active:true};
  let deletes=0,finishedId=12,remaining=null,checkingResult=false;
  const before=requests.filter(path=>path.includes('/remove')).length;
  context.setTimeout=resolve=>resolve();
  let source='/data/homebrew/Test',message='';
  context.window.confirm=text=>{message=text;return confirmed};
  context.saveJSON=async(path,post)=>{
    if(!path.includes('/source-'))return original(path,post);
    assert.equal(post,true);
    if(path.endsWith('/source-info?id=TEST00001')){
      const path=checkingResult?remaining:source;
      checkingResult=false;return {path,review:token};
    }
    if(path.endsWith('/source-status?id=TEST00001')){
      checkingResult=finishedId===12;
      return {...job,active:false,state:'completed',job_id:finishedId};
    }
    assert.equal(path,'/api/installed/source-delete?id=TEST00001&review='+token);
    deletes++;return job;
  };
  confirmed=false;await review();assert.equal(deletes,0);
  confirmed=true;await review();assert.equal(deletes,1);assert.match(status.textContent,/reported deletion of \/data\/homebrew\/Test/);
  source='/data/homebrew/BlackBox.exfat';
  confirmed=false;await review();assert.equal(deletes,1);assert.ok(message.includes(source)&&message.includes('entire .exfat image file'));
  confirmed=true;await review();assert.equal(deletes,2);assert.ok(status.textContent.includes(source));
  remaining='/mnt/usb0/homebrew/Test';await review();assert.match(status.textContent,/still lists \/mnt\/usb0/);
  finishedId=13;await review();assert.match(status.textContent,/unverified/);
  assert.equal(requests.filter(path=>path.includes('/remove')).length,before);
  console.log('Installed title UI checks passed');
})().catch(error=>{console.error(error);process.exitCode=1});
