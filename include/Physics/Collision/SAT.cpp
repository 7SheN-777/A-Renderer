#include "SAT.h"
#include <limits>
#include <algorithm>

namespace
{
    float ProjectionRadius(const OBB& box, Vec3f axis)
    {
        return box.halfExtents.x * std::abs(Dot(box.axes[0], axis))
             + box.halfExtents.y * std::abs(Dot(box.axes[1], axis))
             + box.halfExtents.z * std::abs(Dot(box.axes[2], axis));
    }

    float Extent(const OBB& box, int axis)
    {
        const auto h = box.halfExtents;
        return axis == 0 ? h.x : axis == 1 ? h.y : h.z;
    }

    void ClipFace(std::vector<Vec3f>& polygon, Vec3f origin, Vec3f outward, float limit)
    {
        if (polygon.empty()) return;
        std::vector<Vec3f> clipped;
        Vec3f previous = polygon.back();
        float before = Dot(previous - origin, outward) - limit;
        for (Vec3f current : polygon)
        {
            const float after = Dot(current - origin, outward) - limit;
            if ((before < 0 && after > 0) || (before > 0 && after < 0))
                clipped.push_back(previous + (current - previous) * (before / (before - after)));
            if (after <= 0) clipped.push_back(current);
            previous = current;
            before = after;
        }
        polygon.swap(clipped);
    }

    std::vector<Vec3f> FaceContacts(const OBB& reference, int face, Vec3f normal, const OBB& incident)
    {
        int opposite = 0;
        for (int i = 1; i < 3; ++i)
            if (std::abs(Dot(normal, incident.axes[i])) > std::abs(Dot(normal, incident.axes[opposite])))
                opposite = i;

        const Vec3f center = incident.center - incident.axes[opposite] *
            std::copysign(Extent(incident, opposite), Dot(normal, incident.axes[opposite]));
        const int u = (opposite + 1) % 3, v = (opposite + 2) % 3;
        const Vec3f x = incident.axes[u] * Extent(incident, u);
        const Vec3f y = incident.axes[v] * Extent(incident, v);
        std::vector<Vec3f> points{center-x-y, center+x-y, center+x+y, center-x+y};
        for (int i = 0; i < 3; ++i)
        {
            if (i == face) continue;
            ClipFace(points, reference.center, reference.axes[i], Extent(reference, i));
            ClipFace(points, reference.center, reference.axes[i] * -1, Extent(reference, i));
        }
        const Vec3f surface = reference.center + normal * Extent(reference, face);
        // Only incident vertices at or behind the reference surface carry impulses.
        points.erase(std::remove_if(points.begin(), points.end(), [&](Vec3f p) {
            return Dot(p - surface, normal) > 1e-5f;
        }), points.end());
        for (Vec3f& point : points)
            point = point - normal * (0.5f * Dot(point - surface, normal));
        return points;
    }

    Vec3f EdgeCenter(const OBB& box, int edge, Vec3f toward)
    {
        Vec3f center = box.center;
        for (int i = 0; i < 3; ++i)
            if (i != edge)
                center = center + box.axes[i] * std::copysign(Extent(box, i), Dot(box.axes[i], toward));
        return center;
    }

    Vec3f EdgeContact(const OBB& a, int i, const OBB& b, int j, Vec3f normal)
    {
        const Vec3f ca = EdgeCenter(a, i, normal), cb = EdgeCenter(b, j, normal * -1);
        const Vec3f u = a.axes[i], v = b.axes[j], offset = ca - cb;
        const float ha = Extent(a,i), hb = Extent(b,j);
        const float uv = Dot(u,v), du = Dot(u,offset), dv = Dot(v,offset);
        const Vec3f cross = Cross(u,v);
        float s = Clamp((uv*dv-du) / Dot(cross,cross), -ha, ha);
        const float t = Clamp(dv + uv*s, -hb, hb);
        s = Clamp(uv*t-du, -ha, ha);
        return (ca + u*s + cb + v*t) * 0.5f;
    }

}

std::optional<OBBContact> FindOBBContact(const OBB& a, const OBB& b)
{
    OBBContact contact{{}, (std::numeric_limits<float>::max)()};
    const Vec3f offset = b.center - a.center;
    int bestA = -1, bestB = -1;
    auto overlaps = [&](Vec3f axis, int i, int j)
    {
        const float length = Length(axis);
        if (length < 1e-6f) return true; // Parallel edges have no cross axis.
        axis = axis / length;
        const float distance = Dot(offset, axis);
        const float overlap = ProjectionRadius(a, axis) + ProjectionRadius(b, axis)
                            - std::abs(distance);
        if (overlap < 0) return false;
        if (overlap < contact.penetration)
        {
            contact.normal = axis * (distance < 0 ? -1.0f : 1.0f);
            contact.penetration = overlap;
            bestA = i;
            bestB = j;
        }
        return true;
    };

    for (int i = 0; i < 3; ++i) if (!overlaps(a.axes[i], i, -1)) return std::nullopt;
    for (int j = 0; j < 3; ++j) if (!overlaps(b.axes[j], -1, j)) return std::nullopt;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (!overlaps(Cross(a.axes[i], b.axes[j]), i, j)) return std::nullopt;

    if (bestB < 0) contact.points = FaceContacts(a, bestA, contact.normal, b);
    else if (bestA < 0) contact.points = FaceContacts(b, bestB, contact.normal * -1, a);
    else contact.points.push_back(EdgeContact(a, bestA, b, bestB, contact.normal));
    return contact;
}
