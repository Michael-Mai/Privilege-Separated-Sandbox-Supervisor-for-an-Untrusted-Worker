# Adversarial Tests

- Namespace creation attempt must receive SIGSYS and outcome `policy_denial`.
- A worker sleeping past its deadline must receive SIGKILL and outcome `timeout`.
- Any remaining sandbox cgroup or timeout worker is a cleanup failure.
