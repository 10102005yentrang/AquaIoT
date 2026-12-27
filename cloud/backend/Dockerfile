# Stage 1: Build the JAR using Java 25 JDK
FROM eclipse-temurin:25-jdk-noble AS build
WORKDIR /app

# Copy Maven wrapper and pom.xml first (for faster Docker layer caching)
COPY .mvn/ .mvn
COPY mvnw pom.xml ./
RUN chmod +x mvnw && ./mvnw dependency:go-offline -B

# Copy source code and package the app
COPY src ./src
RUN ./mvnw clean package -DskipTests -B

# Stage 2: Lightweight runtime image using Java 25 JRE
FROM eclipse-temurin:25-jre-noble
WORKDIR /app

# Run as a non-root user for security
RUN useradd -r -u 1001 -s /bin/false appuser
USER appuser

# Copy only the built JAR from Stage 1
COPY --from=build /app/target/*.jar app.jar

EXPOSE 8080
ENTRYPOINT ["java", "-jar", "app.jar"]