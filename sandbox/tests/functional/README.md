# Functional Tests

- `/bin/true` must return supervisor exit 0 and outcome `ok`.
- `/bin/sh -c 'exit 7'` must return supervisor exit 5 and outcome `app_failure`.
