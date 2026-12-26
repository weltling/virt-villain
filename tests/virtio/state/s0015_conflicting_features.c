/* SPDX-License-Identifier: Apache-2.0 */
/*
 * S0015: state_mq_feature_dependency
 *
 * VIRTIO_NET_F_MQ depends on VIRTIO_NET_F_CTRL_VQ. The device must
 * not offer MQ unless it also offers CTRL_VQ.
 */
#include "virtio/virtio_test.h"

static test_result_t test_mq_feature_dependency(struct virtio_dev *dev,
                                                struct vring *vr)
{
    (void)vr;
    if (virtio_pci_feature_offered(dev, VIRTIO_NET_F_MQ) &&
        !virtio_pci_feature_offered(dev, VIRTIO_NET_F_CTRL_VQ))
        TFAIL("device offers MQ without CTRL_VQ");
    return TEST_PASS;
}

REGISTER_TEST(S0015, VIRTIO_PCI_DEVICE_NET, test_mq_feature_dependency,
              "MQ is offered only with CTRL_VQ",
              VIRTIO_SPEC_V1_2, "2.2.2");
