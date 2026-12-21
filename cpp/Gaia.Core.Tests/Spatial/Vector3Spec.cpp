#include <doctest.h>

#include <Spatial/Vector3.h>

namespace Gaia::Core::Tests::Spatial
{
    using namespace Gaia::Core::Spatial;

    /// <summary>Covers <see cref="Vector3" />, its cross product and its value equality.</summary>
    /// <remarks>
    ///     The equality asserts are exact because every component here is a whole number, which products and differences
    ///     of whole numbers keep. The vector's other arithmetic is reached by the specs of the shapes and transforms that use
    ///     it.
    /// </remarks>
    TEST_SUITE("Vector3Spec")
    {
        TEST_CASE("CrossesTwoVectorsOffTheAxes")
        {
            // No component of either vector is zero, so every term of each component counts, and a sign swapped in any of
            // them gives another answer. Two vectors along the axes would leave most terms multiplying a zero.
            Vector3 left(1.0f, 2.0f, 3.0f);
            Vector3 right(4.0f, 5.0f, 6.0f);

            CHECK(Vector3::Cross(left, right) == Vector3(-3.0f, 6.0f, -3.0f));
        }

        TEST_CASE("EqualsOnlyAVectorWithTheSameThreeComponents")
        {
            Vector3 value(1.0f, 2.0f, 3.0f);
            Vector3 same(1.0f, 2.0f, 3.0f);
            Vector3 differingInOneComponent[] = {Vector3(9.0f, 2.0f, 3.0f), Vector3(1.0f, 9.0f, 3.0f),
                                                 Vector3(1.0f, 2.0f, 9.0f)};

            CHECK(value.Equals(same) == true);
            // Port: the Equals(object) assert, "equality survives boxing", which C++ cannot make, since it has no
            // common object type to box a value into.
            CHECK((value == same) == true);
            CHECK((value != same) == false);

            for (Vector3 other : differingInOneComponent)
            {
                CHECK_MESSAGE(value.Equals(other) == false, (other.ToString() + " through Equals"));
                // Port: the Equals(object) assert, which C++ cannot make, as above.
                CHECK_MESSAGE((value == other) == false, (other.ToString() + " through =="));
                CHECK_MESSAGE((value != other) == true, (other.ToString() + " through !="));
            }
        }
    }
}
