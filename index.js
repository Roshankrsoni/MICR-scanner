const { NativeModules } = require('react-native');

exports.scanMICR = async function scanMICR(uri, checkType = 'auto') {
  if (typeof uri !== 'string' || !/^(file|content):\/\//.test(uri)) {
    throw new TypeError('Expected a local image URI');
  }
  const engine = NativeModules.OpenMicr;
  if (!engine) throw new Error('OpenMicr is missing. Rebuild your native app.');
  const formats = { auto: '', USACheck: 'US', CANCheck: 'CA', INDCheck: 'IN', AUSCheck: 'AU', FRACheck: 'FR', ISRCheck: 'IL', UAECheck: 'AE', KWTCheck: 'KW' };
  if (!Object.prototype.hasOwnProperty.call(formats, checkType)) throw new TypeError('Unknown cheque format');
  return JSON.parse(await engine.readLine(uri, formats[checkType]));
};
