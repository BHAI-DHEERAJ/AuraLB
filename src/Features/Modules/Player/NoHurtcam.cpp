#include "NoHurtcam.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BobHurtEvent.hpp>

void NoHurtcam::onEnable()
{
    gFeatureManager->mDispatcher->listen<BobHurtEvent, &NoHurtcam::onBobHurt>(this);
}

void NoHurtcam::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BobHurtEvent, &NoHurtcam::onBobHurt>(this);
}

void NoHurtcam::onBobHurt(BobHurtEvent& event)
{
    if (!event.mMatrix) return;
    if (mRotation.mValue <= 0.f)
    {
        // The hurt bob is applied on the view matrix right before it is used.
        // Replacing the rotation part with the identity removes the shake, the
        // translation (the camera position) is left alone.
        glm::mat4& m = *event.mMatrix;
        const glm::vec3 translation(m[3][0], m[3][1], m[3][2]);
        m = glm::mat4(1.f);
        m[3][0] = translation.x;
        m[3][1] = translation.y;
        m[3][2] = translation.z;
    }
}
