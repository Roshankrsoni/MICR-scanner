const {test} = require('node:test');
const assert = require('node:assert/strict');
const Module = require('module');
const load = Module._load;
const NativeModules = {};
Module._load = function(name, ...rest) {
  return name === 'react-native' ? {NativeModules} : load.call(this,name,...rest);
};
const {scanMICR} = require('../index');
Module._load = load;
test('rejects web addresses and missing bridge',async()=>{
  await assert.rejects(scanMICR('https://invalid'), TypeError);
  await assert.rejects(scanMICR('file:///image'), /missing/);
});
const {execFileSync} = require('node:child_process');
async function scan(raw) {
  NativeModules.OpenMicr = {readLine: async()=>execFileSync('build/fields',[raw],{encoding:'utf8'})};
  return scanMICR('content://local/cheque');
}
test('partial raw data and missing digits survive JSON',async()=>{
  const result=await scan('0012?T');
  assert.deepEqual(result,{raw:'0012?T',groups:['0012?'],layout:null,status:'partial'});
  assert.equal((await scan('')).status,'unreadable');
});
test('Canadian branch and account grouping',async()=>{
  const ca=await scan('U854UT00428D934T009D158D2U');
  assert.equal(ca.transitNumber,'00428-934');
  assert.equal(ca.accountNumber,'009-158-2');
});
test('India with optional account field',async()=>{
  const india=await scan('U013456U600028013T000032U10');
  assert.equal(india.layout,'IN');
  assert.equal(india.accountField,'000032');
  assert.equal((await scan('013456 600028013 10')).branchCode,'013');
});
test('US cheque order and invalid routing checksum',async()=>{
  const us=await scan('T021000021T00341234U1234');
  assert.equal(us.layout,'US');
  assert.equal(us.routingChecksumValid,true);
  assert.equal(us.chequeNumber,'1234');
  assert.equal((await scan('U102030UT021000021T00445566U')).accountNumber,'00445566');
  assert.equal((await scan('T021000022T00341234U')).routingChecksumValid,false);
});
test('US serial before spaced account and partial routing delimiters',async()=>{
  const result=await scan('T021000021T5242 020 052002U');
  assert.equal(result.accountNumber,'020052002');
  assert.equal(result.chequeNumber,'5242');
  assert.equal(result.amountField,undefined);
  const partial=await scan('021000022T 001234567 5225');
  assert.equal(partial.routingChecksumValid,false);
  assert.equal(partial.status,'partial');
  assert.equal(partial.chequeNumber,'5225');
});
