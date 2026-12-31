# SPDX-License-Identifier: Apache-2.0


def vmm_config():
    # The writers need CPUs of their own.
    return {"opts": {"cpus": 4}}
