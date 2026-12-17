import assert from 'node:assert/strict';
let volume,log,mounts,unmounts,opens,active,corrupt,failWrite;
const begin=()=>{assert(!active);active=true};
const end=()=>{assert(active);active=false};
function directory(tree,root=false){
 let closed=false;
 return {
 createDirectory(name){assert(!closed);if(tree.has(name))return false;tree.set(name,new Map());return true},
 openDirectory({path}){assert(!closed&&tree.get(path) instanceof Map);return directory(tree.get(path))},
 *scan(){assert(!closed);yield*tree.keys()},
 move(from,to){assert(tree.has(from)&&!tree.has(to));tree.set(to,tree.get(from));tree.delete(from)},
 openFile({path,mode}){
  assert(!closed);opens++;
  if(mode==='w')tree.set(path,new Uint8Array(0));
  assert(tree.get(path) instanceof Uint8Array);
  let fclosed=false;
  return {
   write(bytes,p){assert(!fclosed&&mode==='w');if(failWrite)throw Error('write');let old=tree.get(path),next=new Uint8Array(Math.max(old.length,p+bytes.length));next.set(old);next.set(bytes,p);tree.set(path,next)},
   flush(){assert(!fclosed)},
   status(){return {size:tree.get(path).length}},
   read(n,p){let a=tree.get(path).slice(p,p+n);if(corrupt&&path==='VERIFY.BIN'&&p===0)a[0]^=1;return a.buffer},
   close(){assert(!fclosed);fclosed=true}
  }
 },
 close(){assert(!closed);closed=true;if(root)unmounts++}
 }
}
const openSDRoot=()=>{assert(active);mounts++;return directory(volume,true)};
const reset=()=>{volume=new Map();log=[];mounts=unmounts=opens=0;active=corrupt=failWrite=false};
const mark=s=>log.push(s);
function bootFileIOProbe(mark) {
  const folder = 'HANI105'
  const nested = 'DATA'
  const size = 131072
  const chunk = 4096
  const note = 'HANI StackChan PH07.105 FAT32 file test\n'
  const noteBytes = Uint8Array.from(note, c => c.charCodeAt(0))
  const pattern = (offset, n) => {
    const a = new Uint8Array(n)
    for (let i = 0; i < n; i++) {
      const p = offset + i
      a[i] = (p ^ (p >>> 8) ^ (p >>> 16) ^ 0x5a) & 255
    }
    return a
  }
  const check = (condition, label) => {
    if (!condition) throw new Error(label)
  }
  const mount = (operation) => {
    begin.call(undefined)
    try {
      const root = openSDRoot()
      try { operation(root) } finally { root.close() }
    } finally { end.call(undefined) }
  }
  const has = (dir, name) => {
    let count = 0
    for (const item of dir.scan()) {
      if (++count > 1024) throw new Error('scan-limit')
      if (item.toUpperCase() === name.toUpperCase()) return true
    }
    return false
  }
  let stage = 'mount-write'
  let created = false
  try {
    mount(root => {
      stage = 'root-list'
      let count = 0
      for (const _ of root.scan()) {
        if (++count > 1024) throw new Error('scan-limit')
      }
      mark('sd-io-root-count-' + count)
      stage = 'mkdir'
      // mkdir returning false means preexisting folder: never open it for writing.
      created = root.createDirectory(folder)
      if (!created) { mark('sd-io-existing-folder-no-write'); return }
      mark('sd-io-mkdir-ok')
      const dir = root.openDirectory({ path: folder })
      try {
        stage = 'nested'
        check(dir.createDirectory(nested), stage)
        mark('sd-io-nested-ok')
        stage = 'text-write'
        const noteFile = dir.openFile({ path: 'NOTE.TXT', mode: 'w' })
        try {
          noteFile.write(noteBytes, 0)
          noteFile.flush()
        } finally { noteFile.close() }
        mark('sd-io-text-write-ok')
        const data = dir.openDirectory({ path: nested })
        try {
          stage = 'binary-write'
          const bin = data.openFile({ path: 'PROBE.BIN', mode: 'w' })
          try {
            for (let p = 0; p < size; p += chunk) bin.write(pattern(p, chunk), p)
            bin.flush()
          } finally { bin.close() }
          mark('sd-io-binary-write-131072')
          stage = 'rename'
          check(!has(data, 'VERIFY.BIN'), 'rename-target-exists')
          data.move('PROBE.BIN', 'VERIFY.BIN')
          check(has(data, 'VERIFY.BIN') && !has(data, 'PROBE.BIN'), 'rename-list')
          mark('sd-io-rename-ok')
        } finally { data.close() }
      } finally { dir.close() }
    })
    mark('sd-io-first-unmount-ok')
    if (!created) return
    stage = 'remount'
    mount(root => {
      mark('sd-io-remount-ok')
      stage = 'list'
      check(has(root, folder), stage)
      const dir = root.openDirectory({ path: folder })
      try {
        check(has(dir, 'NOTE.TXT') && has(dir, nested), stage)
        mark('sd-io-directory-list-ok')
        stage = 'text-read'
        const noteFile = dir.openFile({ path: 'NOTE.TXT', mode: 'r' })
        try {
          check(noteFile.status().size === noteBytes.length, 'text-size')
          const actual = new Uint8Array(noteFile.read(noteBytes.length, 0))
          check(actual.length === noteBytes.length && actual.every((x,i) => x === noteBytes[i]), 'text-content')
        } finally { noteFile.close() }
        mark('sd-io-text-read-ok')
        const data = dir.openDirectory({ path: nested })
        try {
          stage = 'binary-read'
          check(has(data, 'VERIFY.BIN'), stage)
          const bin = data.openFile({ path: 'VERIFY.BIN', mode: 'r' })
          try {
            check(bin.status().size === size, 'binary-size')
            let checksum = 2166136261
            for (let p = 0; p < size; p += chunk) {
              const actual = new Uint8Array(bin.read(chunk, p))
              const expected = pattern(p, chunk)
              check(actual.length === chunk, 'binary-length')
              for (let i = 0; i < chunk; i++) {
                check(actual[i] === expected[i], 'binary-content')
                checksum = Math.imul(checksum ^ actual[i], 16777619) >>> 0
              }
            }
            const random = new Uint8Array(bin.read(333, 32701))
            const expected = pattern(32701, 333)
            check(random.length === 333 && random.every((x,i) => x === expected[i]), 'random-read')
            mark('sd-io-binary-verify-131072-fnv-' + checksum.toString(16))
            mark('sd-io-random-read-ok')
          } finally { bin.close() }
        } finally { data.close() }
      } finally { dir.close() }
    })
    mark('sd-io-second-unmount-ok')
    mark('sd-io-PASS')
  } catch (_) {
    mark('sd-io-FAIL-' + stage)
  }
}


reset();bootFileIOProbe(mark);
assert(log.includes('sd-io-PASS'));assert(log.includes('sd-io-binary-verify-131072-fnv-28509dc5'));assert.equal(mounts,2);assert.equal(unmounts,2);assert(!active);
const saved=volume.get('HANI105').get('NOTE.TXT');const before=opens;log=[];bootFileIOProbe(mark);
assert(log.includes('sd-io-existing-folder-no-write'));assert.equal(opens,before);assert.equal(volume.get('HANI105').get('NOTE.TXT'),saved);assert(!active);
reset();corrupt=true;bootFileIOProbe(mark);assert(log.includes('sd-io-FAIL-binary-read'));assert(!active);assert.equal(mounts,unmounts);
reset();failWrite=true;bootFileIOProbe(mark);assert(log.includes('sd-io-FAIL-text-write'));assert(!active);assert.equal(mounts,unmounts);
console.log('PASS 4 file I/O mock cases: full workflow, existing-folder preservation, corrupted read, write failure cleanup');
