import assert from 'node:assert/strict';
let markers=[], calls=0, fail=false, available=true;
const bootMarker=x=>markers.push(x);
const ns={default:{list(){throw Error('must not call list')}},bootReadOnlyProbe(){calls++;if(fail)throw Error('mount')}};
const Modules={has:()=>available,importNow:(name,namespace)=>namespace?ns:ns.default};
function run(){
    if (Modules.has('stackchan-sdcard')) {
      bootMarker('sd-probe-start')
      try {
        const sd = Modules.importNow('stackchan-sdcard', true)
        if (typeof sd.bootReadOnlyProbe === 'function') {
          sd.bootReadOnlyProbe()
          bootMarker('sd-probe-mounted-closed')
        } else bootMarker('sd-probe-unavailable')
      } catch (_) {
        bootMarker('sd-probe-failed-nonfatal')
      }
      bootMarker('sd-probe-end')
    }

}
run();assert.equal(calls,1);assert.deepEqual(markers,['sd-probe-start','sd-probe-mounted-closed','sd-probe-end']);
fail=true;markers=[];run();assert.equal(calls,2);assert.deepEqual(markers,['sd-probe-start','sd-probe-failed-nonfatal','sd-probe-end']);
available=false;markers=[];run();assert.equal(calls,2);assert.deepEqual(markers,[]);
console.log('PASS 3 dispatch cases: namespace mount, nonfatal failure, unavailable module');
