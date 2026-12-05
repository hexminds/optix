c_examples = [
  'basic',
  'completion',
  'flags',
  'options',
  'subcommands',
  'validators',
  'groups',
  'enums',
  'arrays',
  'env_config',
  'advanced',
  'advanced_features',
  'error_handling',
  'large_cli',
]

foreach example : c_examples
  executable('example_' + example, example + '.c', dependencies: optix_dep)
endforeach

executable('example_cpp_basic', 'cpp_basic.cpp', dependencies: optix_dep)
