Pod::Spec.new do |s|
  s.name = 'OpenMicr'
  s.version = '0.5.3'
  s.summary = 'Free offline MICR check scanner for React Native'
  s.homepage = 'https://www.npmjs.com/package/react-native-check-scan-micr'
  s.license = { :type => 'MIT', :file => 'LICENSE' }
  s.author = 'OpenMICR contributors'
  s.platform = :ios, '15.1'
  s.source = { :http => "https://registry.npmjs.org/react-native-check-scan-micr/-/react-native-check-scan-micr-#{s.version}.tgz" }
  s.source_files = 'ios/*.mm', 'cpp/*.hpp'
  s.frameworks = 'ImageIO', 'CoreGraphics'
  s.dependency 'React-Core'
  s.pod_target_xcconfig = { 'CLANG_CXX_LANGUAGE_STANDARD' => 'c++20' }
end
