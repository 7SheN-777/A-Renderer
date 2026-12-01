#include "PhysicsWorld3D.h"
#include "Scene/Objects/SceneObject3D.h"
#include <algorithm>
#include <stdexcept>

#include "Physics/Collision/SAT.h"

namespace
{
    Vec3f ApplyTensor(const OBB& pose, Vec3f diagonal, Vec3f vector)
    {
        return pose.axes[0] * (diagonal.x * Dot(pose.axes[0], vector))
             + pose.axes[1] * (diagonal.y * Dot(pose.axes[1], vector))
             + pose.axes[2] * (diagonal.z * Dot(pose.axes[2], vector));
    }

    void AdvanceOrientation(SceneObject3D& object, RigidBody3D& body, float dt)
    {
        const Vec3f omega = body.AngularVelocity();
        const float speed = Length(omega);
        if (speed == 0) return;

        const OBB oldPose = object.Bounds();
        const Vec3f inv = body.LocalInverseInertia();
        const Vec3f momentum = ApplyTensor(oldPose, {1/inv.x, 1/inv.y, 1/inv.z}, omega);
        const Vec3f axis = omega / speed;
        const float c = std::cos(speed * dt), s = std::sin(speed * dt);
        auto rotate = [&](Vec3f v) {
            return v*c + Cross(axis,v)*s + axis*(Dot(axis,v)*(1-c));
        };
        const Vec3f x = Normalize(rotate(oldPose.axes[0]));
        const Vec3f z = Normalize(Cross(x, rotate(oldPose.axes[1])));
        const Vec3f y = Cross(z, x);
        object.orientation = {{{x.x,y.x,z.x,0}, {x.y,y.y,z.y,0},
                               {x.z,y.z,z.z,0}, {0,0,0,1}}};
        body.SetAngularVelocity(ApplyTensor(object.Bounds(), inv, momentum));
    }

    struct ContactConstraint
    {
        RigidBody3D& a;
        RigidBody3D& b;
        Vec3f n, ra, rb;
        Vec3f angularA, angularB; // Inverse inertia applied to r cross n.
        float effectiveMass;
        float targetSpeed = 0;
        float impulse = 0;

        float friction = 0;
        Vec3f t1{}, t2{}, angularA1{}, angularA2{}, angularB1{}, angularB2{};
        double k11 = 0, k12 = 0, k22 = 0;
        double mass11 = 0, mass12 = 0, mass22 = 0;
        Vec2f tangentImpulse{};

        void PrepareFriction(const OBB& boxA, const OBB& boxB, float coefficient)
        {
            friction = coefficient;
            if (friction == 0) return;
            const Vec3f seed = std::abs(n.x) < 0.8f ? Vec3f{1,0,0} : Vec3f{0,1,0};
            t1 = Normalize(Cross(n, seed));
            t2 = Cross(n, t1);
            const Vec3f qa1 = Cross(ra,t1), qa2 = Cross(ra,t2);
            const Vec3f qb1 = Cross(rb,t1), qb2 = Cross(rb,t2);
            angularA1 = ApplyTensor(boxA, a.LocalInverseInertia(), qa1);
            angularA2 = ApplyTensor(boxA, a.LocalInverseInertia(), qa2);
            angularB1 = ApplyTensor(boxB, b.LocalInverseInertia(), qb1);
            angularB2 = ApplyTensor(boxB, b.LocalInverseInertia(), qb2);
            const double inverseMass = double(a.InverseMass()) + b.InverseMass();
            k11 = inverseMass + Dot(qa1,angularA1) + Dot(qb1,angularB1);
            k22 = inverseMass + Dot(qa2,angularA2) + Dot(qb2,angularB2);
            k12 = double(Dot(qa1,angularA2)) + Dot(qb1,angularB2);
            const double det = k11*k22 - k12*k12;
            if (det <= 0) return;
            mass11 = k22/det;
            mass12 = -k12/det;
            mass22 = k11/det;
        }

        Vec3f RelativeVelocity() const
        {
            const Vec3f va = a.Velocity() + Cross(a.AngularVelocity(), ra);
            const Vec3f vb = b.Velocity() + Cross(b.AngularVelocity(), rb);
            return vb - va;
        }

        void SolveFriction()
        {
            const Vec3f velocity = RelativeVelocity();
            const float u = Dot(velocity,t1), v = Dot(velocity,t2);
            Vec2f total = tangentImpulse - Vec2f{float(mass11*u + mass12*v),
                                                 float(mass12*u + mass22*v)};
            // Stick if feasible; otherwise oppose the free slip at the Coulomb limit.
            const float limit = friction * impulse;
            const float length = std::hypot(total.x, total.y);
            if (length > limit)
            {
                // Remove this contact's previous tangent impulse from its velocity.
                const double slip1 = u - k11*tangentImpulse.x - k12*tangentImpulse.y;
                const double slip2 = v - k12*tangentImpulse.x - k22*tangentImpulse.y;
                const double slip = std::hypot(slip1, slip2);
                if (slip > 0)
                    total = {float(-limit*slip1/slip), float(-limit*slip2/slip)};
                else
                    total = {};
            }
            const Vec2f delta = total - tangentImpulse;
            tangentImpulse = total;
            const Vec3f linear = t1*delta.x + t2*delta.y;
            a.SetVelocity(a.Velocity() - linear*a.InverseMass());
            b.SetVelocity(b.Velocity() + linear*b.InverseMass());
            a.SetAngularVelocity(a.AngularVelocity() - (angularA1*delta.x + angularA2*delta.y));
            b.SetAngularVelocity(b.AngularVelocity() + (angularB1*delta.x + angularB2*delta.y));
        }

        void Solve()
        {
            const float delta = effectiveMass * (targetSpeed - Dot(RelativeVelocity(), n));
            const float total = Max(0.0f, impulse + delta);
            const float j = total - impulse;
            impulse = total;
            a.SetVelocity(a.Velocity() - n * (j*a.InverseMass()));
            b.SetVelocity(b.Velocity() + n * (j*b.InverseMass()));
            a.SetAngularVelocity(a.AngularVelocity() - angularA*j);
            b.SetAngularVelocity(b.AngularVelocity() + angularB*j);
            if (friction > 0) SolveFriction();
        }
    };
}

PhysicsWorld3D::~PhysicsWorld3D()
{
    while (!m_objects.empty())
        Detach(*m_objects.back());
}

RigidBody3D& PhysicsWorld3D::AttachDynamic(SceneObject3D& object, float mass)
{
    if (!(mass > 0 && std::isfinite(mass) && std::isfinite(1.0f / mass)))
        throw std::invalid_argument("Dynamic body mass must have a finite positive inverse");
    return Attach(object, 1.0f / mass);
}

RigidBody3D& PhysicsWorld3D::AttachStatic(SceneObject3D& object)
{
    return Attach(object, 0);
}

RigidBody3D& PhysicsWorld3D::Attach(SceneObject3D& object, float inverseMass)
{
    if (object.m_physicsWorld)
        throw std::logic_error("Object already has a rigid body");

    m_objects.push_back(&object);
    auto& body = object.m_body.emplace();
    body.m_inverseMass = inverseMass;
    const Vec3f h = object.HalfExtents();
    body.m_localInverseInertia = {3*inverseMass / (h.y*h.y + h.z*h.z),
                                  3*inverseMass / (h.x*h.x + h.z*h.z),
                                  3*inverseMass / (h.x*h.x + h.y*h.y)};
    object.m_physicsWorld = this;
    return body;
}

void PhysicsWorld3D::Detach(SceneObject3D& object)
{
    if (object.m_physicsWorld != this) return;
    m_objects.erase(std::find(m_objects.begin(), m_objects.end(), &object));
    object.m_physicsWorld = nullptr;
    object.m_body.reset();
}

void PhysicsWorld3D::Update(double elapsedSeconds)
{
    if (!(elapsedSeconds > 0 && std::isfinite(elapsedSeconds))) return;
    constexpr double step = 1.0 / 120.0;
    // Bound catch-up after a debugger pause or a long window stall.
    m_accumulator += (std::min)(elapsedSeconds, 0.25);
    while (m_accumulator + 1e-9 >= step)
    {
        Step(static_cast<float>(step));
        m_accumulator -= step;
    }
}

void PhysicsWorld3D::Step(float dt)
{
    constexpr Vec3f gravity{0, -9.81f, 0};
    for (SceneObject3D* object : m_objects)
    {
        auto& body = *object->m_body;
        if (body.m_inverseMass > 0)
        {
            const Vec3f acceleration = gravity + body.m_force * body.m_inverseMass;
            body.m_velocity = body.m_velocity + acceleration * dt;
            object->position = object->position + body.m_velocity * dt;
            AdvanceOrientation(*object, body, dt);
        }
        body.m_force = {};
    }

    SolveContacts();
}

void PhysicsWorld3D::SolveContacts()
{
    std::vector<ContactConstraint> constraints;
    std::vector<Vec3f> corrections(m_objects.size());
    for (size_t i = 0; i < m_objects.size(); ++i)
    {
        auto& a = *m_objects[i]->Body();
        const OBB boxA = m_objects[i]->Bounds();
        for (size_t j = i+1; j < m_objects.size(); ++j)
        {
            auto& b = *m_objects[j]->Body();
            const float inverseMass = a.InverseMass() + b.InverseMass();
            if (inverseMass == 0) continue;

            const OBB boxB = m_objects[j]->Bounds();
            const auto contact = FindOBBContact(boxA, boxB);
            if (!contact) continue;
            const Vec3f n = contact->normal;
            corrections[i] = corrections[i] - n * (contact->penetration * (a.InverseMass()/inverseMass));
            corrections[j] = corrections[j] + n * (contact->penetration * (b.InverseMass()/inverseMass));
            const float friction = float(std::sqrt(double(a.Friction()) * b.Friction()));
            for (Vec3f point : contact->points)
            {
                const Vec3f ra = point - boxA.center, rb = point - boxB.center;
                const Vec3f qa = Cross(ra,n), qb = Cross(rb,n);
                const Vec3f ia = ApplyTensor(boxA, a.LocalInverseInertia(), qa);
                const Vec3f ib = ApplyTensor(boxB, b.LocalInverseInertia(), qb);
                const float k = inverseMass + Dot(qa, ia) + Dot(qb, ib);
                ContactConstraint row{a,b,n,ra,rb,ia,ib,1/k};
                row.PrepareFriction(boxA, boxB, friction);
                const float speed = Dot(row.RelativeVelocity(), n);
                if (speed < -0.5f)
                    row.targetSpeed = -speed * Max(a.Restitution(), b.Restitution());
                constraints.push_back(row);
            }
        }
    }

    // Revisit all points together; clamp the accumulated impulse to compression.
    for (int iteration = 0; iteration < 20; ++iteration)
        for (auto& row : constraints) row.Solve();
    for (size_t i = 0; i < m_objects.size(); ++i)
        m_objects[i]->position = m_objects[i]->position + corrections[i];
}
