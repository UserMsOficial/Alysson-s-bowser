const fs=require('node:fs'),crypto=require('node:crypto'),path=require('node:path'),assert=require('node:assert/strict');
const dir=path.resolve(process.argv[2]||path.join(__dirname,'../build'));
const read=name=>fs.readFileSync(path.join(dir,name));
const hash=bytes=>crypto.createHash('sha256').update(bytes).digest('hex');
const repo='UserMsOficial/Alysson-s-bowser';
const pin='957959044c1ff6c8e3fe88dd7570f5c04823f510c540ba9c4e57de9c1db77560';
const cfg=JSON.parse(read('canal.json')),blob=Buffer.from(cfg.key,'base64');
assert.equal(cfg.repo,repo);
assert.equal(hash(blob),pin);
assert.equal(blob.length,411);
const raw=read('update.json'),meta=JSON.parse(raw),sig=read('update.sig');
const release=JSON.parse(fs.readFileSync(path.join(__dirname,'release.json')));
assert.equal(meta.repo,repo);
assert.equal(meta.build,release.build);
assert.equal(meta.version,release.version);
assert.deepEqual(meta.notes,release.notes);
assert.equal(sig.length,384);
const pub=crypto.createPublicKey({format:'jwk',key:{kty:'RSA',n:blob.subarray(27).toString('base64url'),e:blob.subarray(24,27).toString('base64url')}});
assert(crypto.verify('sha256',raw,pub,sig),'Assinatura inválida');
assert.equal(hash(read('Aether_Setup.exe')),meta.sha256);
assert.equal(hash(read('Aether.exe')),meta.appSha256);
assert.equal(hash(read('Aether_ARM64.exe')),meta.arm64Sha256)
assert.equal(hash(read('Aether_Setup_ARM64.exe')),meta.arm64SetupSha256)
console.log('OK: build '+meta.build+' / '+meta.version+'; assinatura oficial e quatro SHA-256 válidos.');
