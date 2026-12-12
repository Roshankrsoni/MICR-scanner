const { NativeModules } = require('react-native');

exports.scanMICR = async function scanMICR(uri) {
  if (typeof uri !== 'string' || !/^(file|content):\/\//.test(uri)) {
    throw new TypeError('Expected a local image URI');
  }
  const engine = NativeModules.OpenMicr;
  if (!engine) throw new Error('OpenMicr is missing. Rebuild your native app.');
  return JSON.parse(await engine.readLine(uri));
};
