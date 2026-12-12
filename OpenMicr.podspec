Pod::Spec.new do |s|
  s.name = 'OpenMicr'
  s.version = '0.4.1'
  s.summary = 'Experimental offline MICR line reader for React Native'
  s.homepage = 'https://www.npmjs.com/package/react-native-openmicr'
  s.license = { :type => 'MIT', :file => 'LICENSE' }
  s.author = 'OpenMICR contributors'
  s.platform = :ios, '15.1'
  s.source = { :http => "https://registry.npmjs.org/react-native-openmicr/-/react-native-openmicr-#{s.version}.tgz" }
  s.source_files = 'ios/*.mm', 'cpp/*.hpp'
  s.frameworks = 'ImageIO', 'CoreGraphics'
  s.dependency 'React-Core'
  s.pod_target_xcconfig = { 'CLANG_CXX_LANGUAGE_STANDARD' => 'c++20' }
end
