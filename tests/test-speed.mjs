import assert from 'node:assert/strict';
let logs=[],held=false,corrupt=false,closed=0;
const begin=()=>{assert(!held);held=true},end=()=>{assert(held);held=false};
const openSDRoot=()=>({close(){closed++},openDirectory(){return {close(){closed++},openDirectory(){return {close(){closed++},openFile({mode}){assert.equal(mode,'r');return {close(){closed++},status(){return {size:131072}},read(n,p){return Uint8Array.from({length:n},(_,i)=>{const x=p+i;return ((x^(x>>>8)^(x>>>16)^0x5a)&255)^(corrupt?1:0)}).buffer}}}}}}}});
function bootSpeedProbe(mark) {
  let stage = 'mount'
  begin.call(undefined)
  try {
    const root = openSDRoot()
    try {
      stage = 'directory'
      const dir = root.openDirectory({ path: 'HANI105' })
      try {
        const data = dir.openDirectory({ path: 'DATA' })
        try {
          stage = 'file'
          const file = data.openFile({ path: 'VERIFY.BIN', mode: 'r' })
          try {
            if (file.status().size !== 131072) throw Error('size')
            for (let trial=1; trial<=3; trial++) {
              stage = 'read-' + trial
              let hash=2166136261
              const started=Date.now()
              for (let offset=0; offset<131072; offset+=4096) {
                const a=new Uint8Array(file.read(4096,offset))
                if(a.length!==4096) throw Error('short-read')
                for(let i=0;i<a.length;i++){
                  const p=offset+i
                  if(a[i]!==((p^(p>>>8)^(p>>>16)^0x5a)&255)) throw Error('content')
                  hash=Math.imul(hash^a[i],16777619)>>>0
                }
              }
              const ms=Date.now()-started
              if(hash!==0x28509dc5) throw Error('checksum')
              mark('sd-speed-trial-'+trial+'-bytes-131072-ms-'+ms+'-fnv-'+hash.toString(16))
            }
          } finally { file.close() }
        } finally { data.close() }
      } finally { dir.close() }
    } finally { root.close() }
    mark('sd-speed-PASS')
  } catch (_) {
    mark('sd-speed-FAIL-'+stage)
  } finally { end.call(undefined) }
}


bootSpeedProbe(x=>logs.push(x));assert(logs.includes('sd-speed-PASS'));assert.equal(logs.filter(x=>x.startsWith('sd-speed-trial-')).length,3);assert.equal(closed,4);assert(!held);
logs=[];corrupt=true;bootSpeedProbe(x=>logs.push(x));assert(logs.includes('sd-speed-FAIL-read-1'));assert.equal(closed,8);assert(!held);
console.log('PASS read-only 3 trials and mismatch cleanup');
