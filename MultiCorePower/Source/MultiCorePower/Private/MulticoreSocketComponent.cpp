#include "MulticoreSocketComponent.h"

FMulticoreAnchor UMulticoreSocketComponent::MakeAnchor() const
{
    FMulticoreAnchor A; A.Owner = GetOwner(); A.AttachmentKey = AttachmentKey; return A;
}
