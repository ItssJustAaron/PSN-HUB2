const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const source = fs.readFileSync('Manager/library.js','utf8');
const nodes = {};
function element(tag,textContent){
  return {tag,textContent,children:[],value:'',append(...parts){this.children.push(...parts)},
    replaceChildren(){this.children=[]},setAttribute(){},addEventListener(key,fn){this[key]=fn},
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
vm.runInNewContext(source.slice(source.indexOf('function installedControls()'),source.indexOf('  saveManagerControls(); backgroundControls();'))+'installedControls();',context);
(async()=>{
  const [, ,row,status,list]=nodes['panel-installed'].children[0].children;
  await row.children[1].click();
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
  console.log('Installed title UI checks passed');
})().catch(error=>{console.error(error);process.exitCode=1});
