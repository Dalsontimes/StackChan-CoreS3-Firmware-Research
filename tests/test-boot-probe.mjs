import assert from 'node:assert/strict'
let calls=[],failMount=false,failClose=false;
const begin=()=>calls.push('begin'),end=()=>calls.push('end');
const openSDRoot=()=>{calls.push('mount');if(failMount)throw Error('mount');return {close(){calls.push('close');if(failClose)throw Error('close')}}};
function bootReadOnlyProbe() {
  begin.call(undefined)
  try {
    const root = openSDRoot()
    root.close()
  } finally {
    end.call(undefined)
  }
}


bootReadOnlyProbe();assert.deepEqual(calls,['begin','mount','close','end']);
calls=[];failMount=true;assert.throws(bootReadOnlyProbe);assert.deepEqual(calls,['begin','mount','end']);
calls=[];failMount=false;failClose=true;assert.throws(bootReadOnlyProbe);assert.deepEqual(calls,['begin','mount','close','end']);
console.log('PASS 3 lease cases: success, failed mount, failed close');
