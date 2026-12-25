#pragma once

//std
#include <vector>
#include <cstdint>

namespace sections
{
	class Section;

	class Boundary
	{
	public:
		//constructor
		Boundary(void);

		//destructor
		~Boundary(void);

		//data
		static uint32_t mesh(void);
		static uint32_t mesh(uint32_t);

		uint32_t outlines(void) const;
		uint32_t points(uint32_t) const;
		const double* point(uint32_t, uint32_t) const;

		const std::vector<double>& points(void) const;
		const std::vector<uint32_t>& offsets(void) const;
		const std::vector<uint32_t>& triangles(void) const;

		//outlines
		void add_circle(double, double, double);
		void add_polygon(const std::vector<double>&);

		//print
		void print(void) const;

	private:
		//outlines
		void add_point(double, double);
		void add_fillet(const double*, const double*, const double*);
		void close(void);

		//geometry
		void tessellate(void);
		double area(uint32_t) const;

		//data
		static uint32_t m_mesh;
		std::vector<double> m_points;
		std::vector<uint32_t> m_offsets;
		std::vector<uint32_t> m_triangles;

		//friends
		friend class Section;
	};
}